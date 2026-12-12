/*
 * xmsg_peer.c - a scripted XMSG peer for measuring a SINTRAN (lane 2) node over nd100x's HDLC line.
 *
 * SPDX-License-Identifier: MIT
 *
 * It listens on a TCP port; nd100x connects to it with [controller.hdlc.1] mode = client. The
 * line is the RFC 1662 byte stream nd100x speaks (no escape set, FCS on), with LAPB on top, both
 * from libxmsg (libhdlc byte_frame, libxmsg lapb). The XMSG layer is NOT libxmsg's node: the
 * script writes each SINTRAN header itself, so a test can send any subtype, any Flags1, withhold
 * ACKs, or answer a reachability request (19h) late or never.
 *
 * Every frame in either direction is written to stdout with the time in seconds since the
 * program started (monotonic clock), in hex, plus a one-word decode of the SINTRAN header.
 *
 * Usage: xmsg_peer PORT OWN_NODE PEER_NODE < script
 * Build: tools/xmsg-peer/build.sh (gcc, the libxmsg sources under external/ndmonlib).
 *
 * Script, one command per line, run in order; frames are read and logged all the time.
 * Numbers are hex unless said otherwise. '#' starts a comment.
 *   wait_up SECONDS              wait for LAPB to come up (decimal seconds)
 *   sleep SECONDS                wait, still reading (decimal, fractions allowed)
 *   auto13 0|1                   answer every 19h at once with a 13h (Flags1 FFFF); default 0
 *   autoack 0|1                  ACK every 0Eh/0Ah/0Ch at once (03h, its Flags1, Flags2 0001); default 0
 *   hdr SUB FLAGS1 FLAGS2 [HEX]  send a header: 21 13 00 SUB, dst PEER, src OWN, then HEX bytes
 *   raw HEX                      send this information field as it is
 *   expect SUB SECONDS           wait for a frame of that subtype; logs EXPECT-OK or EXPECT-TIMEOUT
 *   mark TEXT                    write TEXT into the log
 *   cut SECONDS                  close the TCP connection (LAPB forced down, no DISC sent) and
 *                                close every new connection at once for SECONDS (decimal), then
 *                                take the next one as usual; each refused one is logged
 *   quit                         take LAPB down and stop
 * A 19h's Flags1 and Flags2 seen last are kept: "hdr 13 last19 0001" echoes its Flags1.
 */
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "libhdlc/byte_frame.h"
#include "libxmsg/lapb/lapb.h"
#include "libxmsg/sintran/sintran_hdr.h"
#include "libxmsg_tcp/xmsg_tcp.h"

static XmsgTcp g_tcp;
static LapbLink g_lapb;
static byte_frame_rx g_rx;
static uint8_t g_rx_buf[XMSG_LAPB_N1 + 8];
static struct timespec g_t0;
static uint16_t g_own, g_peer;
static bool g_auto13, g_autoack;
static uint16_t g_last19_f1 = 0xFFFF;
static int g_last_sub = -1; /* subtype of the last information field taken, for expect */
static double g_refuse_until;  /* cut: connections before this time are closed at once */

static double now_s(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)(t.tv_sec - g_t0.tv_sec) + (double)(t.tv_nsec - g_t0.tv_nsec) / 1e9;
}

static uint32_t now_ms(void)
{
    return (uint32_t)(now_s() * 1000.0);
}

static void log_frame(const char *dir, const uint8_t *f, size_t n)
{
    printf("%8.3f %s ", now_s(), dir);
    for (size_t i = 0; i < n; i++)
        printf("%02X ", f[i]);
    /* A LAPB I-frame has an even control byte; its information starts at byte 2. */
    if (n >= 2 + SINTRAN_HDR_SIZE && (f[1] & 1) == 0)
    {
        SintranHeader h;
        int rc = sintran_hdr_parse(f + 2, n - 2, &h);
        printf("  [%02Xh F1 %04X F2 %04X hop %02X%s]", h.subtype, h.flags1, h.flags2, h.hop,
               rc == 0 ? "" : " BAD-CHECKSUM");
    }
    printf("\n");
    fflush(stdout);
}

static void flush_tx(void)
{
    uint8_t fr[XMSG_LAPB_N1 + 4];
    uint8_t enc[2 * (XMSG_LAPB_N1 + 8) + 4];
    int n;
    while ((n = lapb_pull_tx(&g_lapb, fr, sizeof fr)) > 0)
    {
        size_t e = byte_frame_encode_accm(fr, (size_t)n, BYTE_FRAME_ACCM_NONE, true, enc, sizeof enc);
        log_frame("OUT", fr, (size_t)n);
        XmsgTransportPort p = xmsg_tcp_port(&g_tcp);
        size_t off = 0;
        while (off < e)
        {
            int w = p.write(p.ctx, enc + off, e - off);
            if (w < 0)
                return;
            off += (size_t)w;
        }
    }
}

static void send_info(const uint8_t *info, size_t len)
{
    uint8_t *slot;
    size_t cap;
    if (lapb_tx_reserve(&g_lapb, &slot, &cap) != XMSG_OK || len > cap)
    {
        printf("%8.3f NOTE cannot send now (link down or window full)\n", now_s());
        return;
    }
    memcpy(slot, info, len);
    lapb_tx_commit(&g_lapb, len, now_ms());
    flush_tx();
}

static void send_hdr(uint8_t sub, uint16_t f1, uint16_t f2, const uint8_t *tail, size_t tlen)
{
    uint8_t buf[XMSG_LAPB_N1];
    SintranHeader h;
    sintran_hdr_fill(&h, sub, g_peer, g_own, f1, f2);
    sintran_hdr_write(buf, &h);
    if (tlen > sizeof buf - SINTRAN_HDR_SIZE)
        tlen = sizeof buf - SINTRAN_HDR_SIZE;
    memcpy(buf + SINTRAN_HDR_SIZE, tail, tlen);
    send_info(buf, SINTRAN_HDR_SIZE + tlen);
}

static void on_info(void *ctx, const uint8_t *info, size_t len)
{
    (void)ctx;
    SintranHeader h;
    if (len < SINTRAN_HDR_SIZE)
        return;
    (void)sintran_hdr_parse(info, len, &h);
    g_last_sub = h.subtype;
    if (h.subtype == SINTRAN_SUBTYPE_REACH_REQUEST)
    {
        g_last19_f1 = h.flags1;
        if (g_auto13)
            send_hdr(SINTRAN_SUBTYPE_REACH_REPLY, 0xFFFF, 0x0001, NULL, 0);
    }
    else if (g_autoack && (h.subtype == SINTRAN_SUBTYPE_DATA || h.subtype == SINTRAN_SUBTYPE_FIRST_FRAG ||
                           h.subtype == SINTRAN_SUBTYPE_CONTINUATION))
        send_hdr(SINTRAN_SUBTYPE_ACK, h.flags1, 0x0001, NULL, 0);
}

static void on_state(void *ctx, LapbState st, bool up, const char *why)
{
    (void)ctx;
    printf("%8.3f LAPB %s up=%d %s\n", now_s(), lapb_state_name(st), up ? 1 : 0, why ? why : "");
    fflush(stdout);
}

/* Read and run timers for `secs` seconds. */
static void pump(double secs)
{
    double end = now_s() + secs;
    uint8_t buf[4096];
    do
    {
        if (!xmsg_tcp_connected(&g_tcp))
        {
            if (xmsg_tcp_accept(&g_tcp) == 1 && now_s() < g_refuse_until)
            {
                printf("%8.3f TCP connection REFUSED (cut)\n", now_s());
                xmsg_tcp_disconnect(&g_tcp);
            }
            else if (xmsg_tcp_connected(&g_tcp))
            {
                printf("%8.3f TCP peer connected\n", now_s());
                byte_frame_rx_reset(&g_rx);
            }
        }
        else
        {
            int n = xmsg_tcp_recv(&g_tcp, buf, sizeof buf);
            if (n < 0 && n != 0)
            {
                printf("%8.3f TCP peer gone\n", now_s());
                lapb_force_down(&g_lapb);
            }
            size_t off = 0;
            while (n > 0 && off < (size_t)n)
            {
                size_t used;
                byte_frame_rx_status st = byte_frame_rx_feed(&g_rx, buf + off, (size_t)n - off, &used);
                off += used;
                if (st == BYTE_FRAME_RX_FRAME)
                {
                    size_t fl;
                    const uint8_t *f = byte_frame_rx_frame(&g_rx, &fl);
                    log_frame("IN ", f, fl);
                    lapb_rx_frame(&g_lapb, f, fl, now_ms());
                }
            }
            lapb_tick(&g_lapb, now_ms());
            flush_tx();
        }
        struct timespec ts = {0, 5 * 1000 * 1000};
        nanosleep(&ts, NULL);
    } while (now_s() < end);
}

static size_t parse_hex(const char *s, uint8_t *out, size_t cap)
{
    size_t n = 0;
    unsigned v;
    int k;
    while (n < cap && sscanf(s, " %2x%n", &v, &k) == 1)
    {
        out[n++] = (uint8_t)v;
        s += k;
    }
    return n;
}

int main(int argc, char **argv)
{
    if (argc != 4)
    {
        fprintf(stderr, "usage: xmsg_peer PORT OWN_NODE PEER_NODE < script\n");
        return 2;
    }
    clock_gettime(CLOCK_MONOTONIC, &g_t0);
    {
        /* The wall-clock time of 0.000, to set this log against a console transcript's date stamps. */
        struct timespec w;
        clock_gettime(CLOCK_REALTIME, &w);
        printf("   0.000 START wall %lld.%09ld\n", (long long)w.tv_sec, w.tv_nsec);
    }
    g_own = (uint16_t)atoi(argv[2]);
    g_peer = (uint16_t)atoi(argv[3]);
    xmsg_tcp_init(&g_tcp);
    if (xmsg_tcp_listen(&g_tcp, NULL, (uint16_t)atoi(argv[1])) != XMSG_OK)
    {
        fprintf(stderr, "xmsg_peer: cannot listen on port %s\n", argv[1]);
        return 2;
    }
    byte_frame_rx_init(&g_rx, g_rx_buf, sizeof g_rx_buf, true);
    LapbConfig cfg;
    lapb_config_default(&cfg, g_own);
    lapb_init(&g_lapb, &cfg, NULL, on_info, on_state);

    char line[2048];
    while (fgets(line, sizeof line, stdin))
    {
        char *hash = strchr(line, '#');
        if (hash)
            *hash = 0;
        char cmd[32] = "";
        int k = 0;
        if (sscanf(line, "%31s%n", cmd, &k) != 1)
            continue;
        const char *rest = line + k;
        if (strcmp(cmd, "wait_up") == 0)
        {
            double s = atof(rest), end = now_s() + s;
            while (!lapb_is_up(&g_lapb) && now_s() < end)
            {
                if (xmsg_tcp_connected(&g_tcp) && g_lapb.state == LAPB_DISCONNECTED)
                {
                    lapb_connect(&g_lapb, now_ms());
                    flush_tx();
                }
                pump(0.05);
            }
            printf("%8.3f WAIT_UP %s\n", now_s(), lapb_is_up(&g_lapb) ? "up" : "TIMEOUT");
        }
        else if (strcmp(cmd, "sleep") == 0)
            pump(atof(rest));
        else if (strcmp(cmd, "auto13") == 0)
            g_auto13 = atoi(rest) != 0;
        else if (strcmp(cmd, "autoack") == 0)
            g_autoack = atoi(rest) != 0;
        else if (strcmp(cmd, "hdr") == 0)
        {
            unsigned sub, f2;
            char f1s[16];
            int kk = 0;
            if (sscanf(rest, "%x %15s %x%n", &sub, f1s, &f2, &kk) == 3)
            {
                unsigned f1 = strcmp(f1s, "last19") == 0 ? g_last19_f1 : (unsigned)strtoul(f1s, NULL, 16);
                uint8_t tail[XMSG_LAPB_N1];
                size_t tl = parse_hex(rest + kk, tail, sizeof tail);
                send_hdr((uint8_t)sub, (uint16_t)f1, (uint16_t)f2, tail, tl);
            }
        }
        else if (strcmp(cmd, "raw") == 0)
        {
            uint8_t b[XMSG_LAPB_N1];
            size_t n = parse_hex(rest, b, sizeof b);
            if (n)
                send_info(b, n);
        }
        else if (strcmp(cmd, "expect") == 0)
        {
            unsigned sub;
            double s;
            if (sscanf(rest, "%x %lf", &sub, &s) == 2)
            {
                double end = now_s() + s;
                g_last_sub = -1;
                while (g_last_sub != (int)sub && now_s() < end)
                    pump(0.02);
                printf("%8.3f EXPECT-%s %02Xh\n", now_s(), g_last_sub == (int)sub ? "OK" : "TIMEOUT", sub);
            }
        }
        else if (strcmp(cmd, "cut") == 0)
        {
            g_refuse_until = now_s() + atof(rest);
            xmsg_tcp_disconnect(&g_tcp);
            lapb_force_down(&g_lapb);
            printf("%8.3f CUT for%s", now_s(), rest);
            pump(atof(rest));
            printf("%8.3f CUT over\n", now_s());
        }
        else if (strcmp(cmd, "mark") == 0)
            printf("%8.3f MARK%s", now_s(), rest);
        else if (strcmp(cmd, "quit") == 0)
            break;
        fflush(stdout);
    }
    lapb_disconnect(&g_lapb, now_ms());
    pump(0.5);
    xmsg_tcp_close(&g_tcp);
    return 0;
}
