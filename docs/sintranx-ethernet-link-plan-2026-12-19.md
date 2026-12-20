# sintranx on the ND Ethernet link through a hub - PROPOSAL (2026-12-19)

Status: a proposal for Ronny. Nothing here is built. It changes the structure of sintranx and
adds an entry point to ndmonlib, so it waits for his yes.

## What sintranx does today (read in the code, 2026-12-19)

- sintranx `src/net/xlink.c` (524 lines) and `xlink.h` are wiring only. One TCP line, taken from
  the `"link"` key of `SINTRANX/settings/XMSG.json` (`mode` listen/connect, `address`, `port`,
  `logical_unit`, `remote_number`, `remote_name`). The bytes on the line are libxmsg's `xmsg::tcp`:
  the HDLC byte stream that `nd100x --hdlc` speaks.
- Everything XMSG is in ndmonlib `src/net/mon_xmsg_net.c`. `mon_xmsg_net_link_add(net, lu, io)`
  builds one libxmsg node per link with `xmsg_node_init`, which is always the LAPB link.
  `mon_xmsg_net_input(net, lu, bytes, ...)` takes the byte stream, and `MonXmsgLinkIo.write` sends
  encoded bytes back.
- xlink.c's thread: accept or connect, then `mon_xrout_start_link` (START-LINK, which sends SABM),
  read and feed with `mon_xmsg_net_input`, `mon_xmsg_net_tick`, and `link_lost` / `link_back`
  when the line drops or returns.

## What libxmsg already has for Ethernet (built, tested, pushed)

- `xmsg_node_init_ndeth(node, cfg, ports, cb, eth_link, local_link_id, peer_system, transport)`:
  the node on the ND Ethernet link, a port of RetroIO NdLinkLayer.
- `xmsg::tcp` `xmsg_reth_*`: the RETH stream that RetroServer's hub and nd100x's
  `[controller.eth.0] net = tcp:` speak. This is "RETH" plus a version byte, then each frame as a
  2-byte length followed by the frame.
- Proven live on 2026-12-19: a file read through a private RetroServer hub, from a private nd100x
  BIGDISK0 copy on the same hub, came back byte for byte. A capture through the new frame tap
  (`xmsg::pcap`) reads cleanly in tshark.

## Proposed change

1. **ndmonlib (one addition, in its own root repository, then pins moved as usual):**
   - `mon_xmsg_net_link_add_ndeth(net, lu, local_link_id, peer_system, send_frame)`: the same as
     `link_add`, but it builds the node with `xmsg_node_init_ndeth`;
   - `mon_xmsg_net_input_frame(net, lu, frame, len, now_ms, why)`: feeds whole Ethernet frames
     (`xmsg_node_feed_frame`).
   - Everything above the node (XROUT, the reachability exchange, resends, `link_lost` and
     `link_back`) stays as it is.
2. **sintranx xlink.c:** a third `mode`, `"hub"`, with `address` and `port` (the hub) and
   `remote_number`. It connects with `xmsg_tcp_connect`, runs `xmsg_reth_start`, and passes each
   frame from `xmsg_reth_poll` to `mon_xmsg_net_input_frame`. The `listen` and `connect` modes
   (HDLC) stay as they are.
3. **Tests first:**
   - ndmonlib: a unit test with two networks joined frame to frame;
   - sintranx: a test of reading the setting;
   - then a live test against a PRIVATE hub with a private nd100x. Never the real D100, never hub
     5010.

## Open points (NOT VALIDATED, to be measured before coding)

- **START-LINK on Ethernet.** On HDLC it sends SABM. What SINTRAN's START-LINK does on an
  Ethernet logical unit has not been measured. Measured so far: our connection request (kind 0F)
  is refused (kind 60) until "Network server ENNS0 started", and accepted after it.
- **One link per remote system.** The Ethernet link talks to one peer system, and
  `MON_XMSG_NET_LINKS` is 4. Reaching several systems on one hub would need one link each, or a
  change to how the ND Ethernet link is designed.
- **Which local link id to use.** The tests use 0x2143. Whether sintranx should choose its own id,
  or read one from the setting, is not decided.
- **What the hub forwards to whom.** Not read in RetroIO yet. Our node already drops frames sent to
  another ND address (08-00-26 prefix). Others, such as broadcast, still reach it
  (libxmsg `xmsg_link_ndeth.c`).

## Cost

- ndmonlib: about 60 lines plus a test.
- sintranx xlink.c: about 80 lines plus the setting.
- Pins: libxmsg is already in ndmonlib; ndmonlib moves into nd500x, nd100x and sintranx through MON
  lane 2.
