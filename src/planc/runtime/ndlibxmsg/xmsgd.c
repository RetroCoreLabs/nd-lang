/*
 * xmsgd.c - ndxmsgd, the message system process for native PLANC programs.
 *
 *      ndxmsgd [--port TCP-PORT] [--system SYSTEM-NUMBER]
 *
 * Start it once, before the programs that use XMSG (the chat server and clients): it is
 * the XMSG kernel and XROUT of a SINTRAN machine, START-XMSG, for one host. It listens on
 * the loopback address only.
 *
 * The settings come from the command line, or else from the environment, or else are
 * these:
 *      PLANC_XMSG_PORT     the TCP port       4750
 *      PLANC_XMSG_SYSTEM   the system number  100      (the measured machine was D100)
 *
 * It prints one line when it is ready, "ndxmsgd: ready system S port P", and runs until
 * it is killed.
 */
#include "xmsg_kernel.h"
#include "xmsg_server.h"

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    MAX_TCP_PORT = 65535,
    STEP_MS = 500
};

static uint32_t number_of(const char *text, uint32_t fallback, uint32_t max)
{
    char *end;
    uint64_t v;
    if (!text || !text[0])
    {
        return fallback;
    }
    v = strtoul(text, &end, 10);
    return (*end == 0 && v <= max) ? (uint32_t)v : fallback;
}

int main(int argc, char **argv)
{
    uint32_t port = number_of(getenv("PLANC_XMSG_PORT"), XSRV_DEFAULT_TCP_PORT, MAX_TCP_PORT);
    uint32_t system = number_of(getenv("PLANC_XMSG_SYSTEM"), XMK_DEFAULT_SYSTEM, 16383);
    xsrv *s;
    int a;

    for (a = 1; a < argc; a++)
    {
        if (strcmp(argv[a], "--port") == 0 && a + 1 < argc)
        {
            port = number_of(argv[++a], port, MAX_TCP_PORT);
        }
        else if (strcmp(argv[a], "--system") == 0 && a + 1 < argc)
        {
            system = number_of(argv[++a], system, 16383);
        }
        else
        {
            fprintf(stderr, "usage: ndxmsgd [--port TCP-PORT] [--system SYSTEM-NUMBER]\n");
            return 2;
        }
    }
    s = xsrv_new((uint32_t)system, (uint16_t)port);
    if (!s)
    {
        fprintf(stderr,
                "ndxmsgd: cannot listen on port %" PRIu32 " (is another ndxmsgd running?)\n", port);
        return 1;
    }
    printf("ndxmsgd: ready system %" PRIu32 " port %u\n", system, (unsigned)xsrv_tcp_port(s));
    fflush(stdout);
    for (;;)
    {
        if (xsrv_step(s, STEP_MS) < 0)
        {
            break;
        }
    }
    xsrv_free(s);
    return 1;
}
