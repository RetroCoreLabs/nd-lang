# A link interface for libxmsg: XMSG over HDLC/LAPB or over Ethernet (design, 2026-12-19)

Ronny approved, 2026-12-19: "a small interface between the XMSG layer and the link below it
(HDLC's LAPB, or Ethernet), so XMSG doesn't care which link it uses and pcap fits in later."
And: the XMSG layer lives **outside nd100x**, in libxmsg. nd100x's HDLC and Ethernet cards are
not changed.

This page is a design only. **No code has been written.** Things not read in code are marked
NOT VALIDATED.

Read for this page: libxmsg (`72aef6e`, 2026-12-17) `src/libxmsg/xmsg_ports.h`,
`xmsg/xmsg_node.h`, the LAPB and framing calls in `xmsg/xmsg_node.c`, `lapb/lapb.h`,
`src/libxmsg_tcp/xmsg_tcp.h`, `extras/docs/libraries/architecture.md`, README; ndmonlib
`src/net/mon_xmsg_net.c` (top); sintranx `src/net/xlink.c` (top); nd100x
`src/devices/ethernet/net/eth_net.h`, `src/devices/hdlc/hdlc_frame.h`; RetroIO
`RetroIO.Protocols.Xmsg.Node/src/Seam/ILink.cs`, `LinkXmsgTransport.cs`,
`RetroIO.Protocols.Xmsg/src/Codec/IXmsgTransport.cs`,
`RetroIO.Protocols.Xmsg.Ethernet/src/NdLinkLayer.cs` and `NdLinkHeader.cs` (top comments),
`RetroIO.Network.Ethernet/src/Links/EthernetLinkWire.cs`.

## 1. How libxmsg is built today

```mermaid
flowchart TB
    A["ndmonlib mon_xmsg_net, or a tool (host_tad_telnet, XMSGGW)"] --> N
    subgraph N["XmsgNode (xmsg_node.c)"]
      D["datagrams, Flags1, fragments, reachability, sessions, XROUT"]
      L["LapbLink (lapb.c) - called directly, 37 calls"]
      F["byte framer (libhdlc byte_frame) - async framing only"]
      D --> L --> F
    end
    F -->|"XmsgTransportPort.write(bytes)"| T["host transport: libxmsg_tcp, a serial line, a test"]
    T -->|"xmsg_node_feed(bytes) / xmsg_node_feed_frame(frame)"| N
```

What exists and works:

- **`XmsgTransportPort`** (`xmsg_ports.h`) - the bytes-out hook: `write(ctx, bytes, len)`, never
  blocks, plus an optional `line_speed`. With `XMSG_FRAMING_ASYNC` the bytes are the flag-delimited
  HDLC stream (`0x7E` flags, `0x7D` escapes, FCS-16); with `XMSG_FRAMING_RAW` each write is one
  whole frame for line hardware that does its own framing (`xmsg_node.h:59-63`).
- **Bytes in:** `xmsg_node_feed()` (async) or `xmsg_node_feed_frame()` (raw).
- **`libxmsg_tcp`** - a separate, optional library (`xmsg::tcp`) that carries the async stream
  over one TCP socket, the same stream nd100x's `--hdlc` speaks (`xmsg_tcp.h:1-25`). sintranx
  uses it (`xlink.c:21,37`).

What is missing:

- The node calls LAPB **directly**. Counted in `xmsg_node.c`: `lapb_tx_free_slots` 7,
  `lapb_tx_cancel` 6, `lapb_tx_reserve` 5, `lapb_tx_commit` 5, `lapb_state` 3, `lapb_pull_tx` 2,
  and `lapb_init`, `lapb_connect`, `lapb_disconnect`, `lapb_force_down`, `lapb_rx_frame`,
  `lapb_tick`, `lapb_peer_node` once each. The byte framer is driven from the node too
  (`xmsg_node.c:102-106, 140-141, 985-994, 1346-1395`).
- **There is no Ethernet link anywhere in libxmsg** (`grep -i ethernet` over every `.c` file in
  `src/` finds nothing).
- There is no place to watch frames for a capture file.

## 2. What XMSG needs from a link

Read off what `xmsg_node.c` asks LAPB for today:

| Need | Today (LAPB) | Where in `xmsg_node.c` |
|---|---|---|
| Start the link, stop it, and forget it when the carrier is gone | `lapb_connect`, `lapb_disconnect`, `lapb_force_down` | 125, 132, 139 |
| Know whether the link is up, and be told when that changes | `lapb_state`, the `on_state` callback | 53-74, 1438 |
| Send **one information field** (SINTRAN header onward), in order, delivered once | `lapb_tx_reserve` (a buffer inside the window slot, no copy), `lapb_tx_commit`, `lapb_tx_cancel` | 708-726, 1068-1127, 1282-1290 |
| Know how many fields can go now (a fragmented datagram needs **two** slots together) | `lapb_tx_free_slots` | 1033, 1090, 1152, 1277-1317 |
| Receive one information field, in order, once | the `on_info` callback | 946 |
| The number of the machine at the other end, once learned | `lapb_peer_node` | 429 |
| Timers | `lapb_tick` | 1423 |
| Frames in from the transport, frames out to it | `lapb_rx_frame`, `lapb_pull_tx` + framer | 972, 1368-1388 |

That list is the interface. It is the same shape as RetroIO's C# `ILink` (`Start`, `Stop`,
`SendData(one information field)`, `PayloadReceived`, `StatusChanged`), which already carries
XMSG over both HDLC/LAPB and Ethernet. The one thing the C node needs that `ILink` does not show
is **free slots**, because the C node builds its datagram straight into the link's buffer and
must know before it starts that both fragments of a long datagram will fit.

## 3. The proposed interface

One header, `src/libxmsg/link/xmsg_link.h`. A link is a small table of functions plus its own
state, the same style as `XmsgTransportPort` (tables, not link-time symbols, so one program can
run several links of different kinds - the reason given at the top of `xmsg_ports.h`).

```c
/* Sketch, not final. No heap, no threads, never blocks - as the rest of libxmsg. */
typedef enum XmsgLinkState {
    XMSG_LINK_DOWN, XMSG_LINK_STARTING, XMSG_LINK_UP, XMSG_LINK_STOPPING, XMSG_LINK_FAILED
} XmsgLinkState;

typedef struct XmsgLinkUp {          /* filled in by the node: the link calls these */
    void *ctx;
    void (*info)(void *ctx, const uint8_t *info, size_t len, uint32_t now_ms);
    void (*state)(void *ctx, XmsgLinkState state, const char *reason);
} XmsgLinkUp;

typedef struct XmsgLinkOps {
    int     (*start)(void *link, uint32_t now_ms);
    int     (*stop)(void *link, uint32_t now_ms);
    void    (*carrier_lost)(void *link);                 /* the transport went away */
    XmsgLinkState (*state)(const void *link);
    int     (*free_slots)(const void *link);
    int     (*reserve)(void *link, uint8_t **info, size_t *cap);
    int     (*commit)(void *link, size_t len, uint32_t now_ms);
    void    (*cancel)(void *link);
    int32_t (*peer_node)(const void *link);              /* -1 until learned */
    int     (*rx)(void *link, const uint8_t *bytes, size_t len, uint32_t now_ms);
    int     (*tick)(void *link, uint32_t now_ms);        /* timers, and pushes frames out */
} XmsgLinkOps;

typedef struct XmsgLink {
    const XmsgLinkOps *ops;
    void *self;                      /* XmsgLinkLapb or XmsgLinkNdEth */
} XmsgLink;
```

The node keeps everything it does today above the line (datagrams, Flags1, fragments,
reachability, sessions, XROUT) and talks only to `XmsgLink`. `xmsg_node_feed()` becomes
`link.ops->rx(...)`. The public node functions that ndmonlib and sintranx call
(`xmsg_node_init`, `_feed`, `_tick`, `_send_begin/_commit`, `_link_start`, `_transport_lost`)
keep their names, so ndmonlib `mon_xmsg_net.c` and sintranx `xlink.c` need only the new
configuration field that says which link to make.

### 3.1 LAPB over HDLC (exists; it moves behind the interface)

`XmsgLinkLapb` = the present `LapbLink` + the byte framer + the `XmsgTransportPort`. The code
that is in the node today for this (framer set-up, `lapb_pull_tx` -> `byte_frame_tx_*` ->
`transport.write`, `byte_frame_rx_feed` -> `lapb_rx_frame`) moves into it unchanged. Async and raw
framing stay its options.

Wire: nd100x `--hdlc=<dev>:<port>` (TCP server or client, `modem.c`) speaks the async stream;
`libxmsg_tcp` already dials it. Nothing changes in nd100x.

This step is a **move, not new behaviour**: the whole libxmsg test suite (LAPB, pair tests, TAD
replay against captured traffic, COSMOS) must give the same result before and after, and the
captured-frame tests must stay byte-identical.

### 3.2 ND Ethernet (new; a port of RetroIO's `NdLinkLayer`)

`XmsgLinkNdEth` = the ND link layer that SINTRAN/COSMOS uses on Ethernet, ported to C from
RetroIO `NdLinkLayer.cs` (1385 lines) and checked against the same captured frames RetroIO's
tests use (`NdLinkCaptureConformanceTests`). What RetroIO's comments say it is (read in comments,
not checked against SINTRAN by Claude - NOT VALIDATED here):

- an IEEE 802.3 frame with a **length**, not an EtherType, then LLC with SAP `0xA8` on both sides
  and UI control `0x03` (`Ieee8023Frame.cs:56-81`);
- an 11-byte ND link header: length `0x0B`, `0x02`, the frame kind, `0x00`, a send sequence number
  (modulo 128), the sender's and receiver's link ids, and a kind-dependent word
  (`NdLinkHeader.cs:227-240`);
- data frames (`0x20`) are acknowledged (`0x3F`) with "received sequence plus one"; a send window of
  6 (`NdLinkLayer.cs:180`); the first sequence on a fresh connection is 0 (measured against D100,
  `NdLinkLayer.cs:95`);
- the peer's link id is learned from its first frame, not derived;
- **no retransmission and no reject handling** in RetroIO either, because no capture showed one.
  The C port must not invent one: an unknown frame kind is reported by name, a lost acknowledgement
  stops the link visibly (as RetroIO does), and the gap goes into libxmsg `BUGS.md`.

The ND link layer carries the same information field (SINTRAN header onward) as LAPB does, so
everything above the interface is shared.

Wire for "Ethernet over TCP to a gateway or RetroServer": the format nd100x and RetroIO already
share - five bytes `R E T H` + version 1 each way, then for every frame a 2-byte big-endian length
and the Ethernet frame without FCS; a length of 0 or above 2048 ends the link (`eth_net.h:9-14`,
`EthernetLinkWire.cs:21-30`). This would be a second transport in `libxmsg_tcp`
(`xmsg_tcp_eth_*`), next to the HDLC one, so the core stays socket-free. A node could then join:

- nd100x directly (`--eth0=listen:<port>` on a private copy, the card stays as it is);
- RetroServer's XMSG Ethernet hub. Whether the hub's members speak exactly this `RETH` format was
  NOT VALIDATED (RetroIO `RetroIO.Protocols.Xmsg.Hub/src/HubServer.cs` was not read). Tests use a
  private hub only, never the shared one on port 5010.

### 3.3 Where pcap fits later

At the link's lower edge, where whole frames pass. One optional observer per link:

```c
typedef struct XmsgFrameTap {
    void *ctx;
    void (*frame)(void *ctx, int outgoing, const uint8_t *frame, size_t len, uint32_t now_ms);
} XmsgFrameTap;
```

- `XmsgLinkLapb` calls it with each HDLC frame (address, control, information, FCS) after
  de-framing on the way in and before framing on the way out.
- `XmsgLinkNdEth` calls it with each whole Ethernet frame.
- A separate optional library (`xmsg::pcap`, like `xmsg::tcp`) turns the calls into a pcap file.
  The pcap link-type numbers to use (one for Ethernet, one for LAPB with direction) are to be
  read from the tcpdump link-type list before coding - NOT VALIDATED here. nd100x already writes
  Ethernet pcap (`src/devices/ethernet/net/eth_pcap.c`) and RetroIO's hub has a `PcapWriter.cs`;
  the file layout should match theirs so one Wireshark set-up reads all three.

No core code knows about files; the tap is a function pointer, NULL by default.

## 4. Open questions (to measure or to ask, not to guess)

1. **Fragment size on Ethernet.** The node cuts a datagram at 594 bytes of body into two
   fragments (`XMSG_DG_FIRST_FRAG_BODY`, `xmsg_node.c:1152`), which fits LAPB's N1. Does SINTRAN
   fragment the same way on Ethernet, or send bigger fields? Answer from a capture of a long
   message over Ethernet. Until then the Ethernet link uses the same cut.
2. **Peer node number on Ethernet.** LAPB learns it from the address of the peer's frames. RetroIO
   says the Ethernet link id is "neither the node number nor the system number in the MAC". Where
   the node then learns the peer's system number from (the MAC address, or the first datagram's
   SINTRAN header) must be read in `NdLinkLayer.cs` and `NdMacAddress.cs` before coding.
3. **Connection set-up.** RetroIO's `ILink.Start` comment: "an Ethernet link starts no LAPB,
   because the ND Ethernet link layer has no connection set-up that this side can start", yet
   `NdNpduType` lists CR (`0x0F`, confirmed) and CC (never captured). Which side sends CR, and
   what answers it, must come from the captures.
4. **One node, several links.** Today one `XmsgNode` has one LAPB link; ndmonlib makes one node per
   link. Keep that (simplest), or let one node hold several links like RetroIO's
   `MultiPathLink`? Proposed: keep one link per node for now - it is what ndmonlib and sintranx
   already do.
5. **Function table or a switch on the link kind.** A table (above) matches `xmsg_ports.h`; a
   switch on an enum is smaller on a board. The house C standard (`c-coding-standard`) should
   decide; not checked yet.

## 5. Order of work (when Ronny says go)

1. **HDLC first:** move LAPB and the framer behind `XmsgLink` in libxmsg, nothing else. Every
   existing test gives the same result. Then run the four integration tests that today skip
   because they need a running nd100x (`extras/tests/integration/test_nd100x_*.c`) against a
   private nd100x `--hdlc` copy, never the real D100.
2. **Ethernet link:** `XmsgLinkNdEth` from RetroIO's `NdLinkLayer`, with RetroIO's captured frames
   as test vectors, each test failing first.
3. **Ethernet over TCP:** the `RETH` transport in `libxmsg_tcp`; a pair test between two libxmsg
   nodes; then against a private nd100x `--eth0=listen:<port>` running SINTRAN with COSMOS on
   Ethernet, then against a private RetroServer hub.
4. **pcap:** the frame tap and `xmsg::pcap`.
5. After each libxmsg push: move the pin in ndmonlib, then nd500x, nd100x and sintranx as the
   pin chain requires.
