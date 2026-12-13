# ndlibxmsg - XMSG for native PLANC programs

Written 2026-10-12. Directory `src/planc/runtime/ndlibxmsg`. Tests: `host_unit_xmsg` (195 checks, the
kernel, the server and client over a real loopback socket, and the XMP routines as compiled PLANC
code calls them) and `e2e_chat_host` (the chat server and client through it).

## 1. What it is

On a SINTRAN machine the programs that talk with each other (the chat server and its clients)
use XMSG: a message system in the SINTRAN kernel plus the program XROUT that keeps names. A PLANC
program reaches it through the COSMOS programmers library, product ND-10609: routines called
`XMPxxxx` (`XMPFOPN`, `XMPFGET`, `XMPFRCV`, ...), linked from `XMP-500-B02:NRF` on the ND-500 or
`XMP-100-1-B02:BRF` on the ND-100. On the host there is no SINTRAN, so this library is both
halves, as one host's worth:

```
chat_host_server  ----- loopback TCP ----+
chat_host_client  ----- loopback TCP ----+---- ndxmsgd (the kernel model: ports, names, seats)
   (XMP routines, xmp_planc.c;                 start it once, first - START-XMSG
    message buffers; client, xmsg_client.c)
```

| File | What |
|---|---|
| `xmsg_status.h` | the standard status values, message types, option bits and letter services of `XMP-B02:DEFS`, as named enums |
| `xmsg_wire.h` | the request and reply protocol between a program and `ndxmsgd` (named operations, named flags) |
| `xmsg_kernel.c/.h` | ports, names, connection seats, magic numbers, queues, the XROUT letter. No input or output |
| `xmsg_server.c/.h`, `xmsgd.c` | the kernel behind a loopback socket; `ndxmsgd [--port N] [--system N]` |
| `xmsg_client.c/.h` | a program's connection: one request, one reply, bells read on the side |
| `xmsg_net.c/.h` | the few socket calls, POSIX and Winsock |
| `xmp_planc.c/.h` | the XMP routines for compiled PLANC code (frame, BYTES, WRITE parameters), message buffers |

Settings: `PLANC_XMSG_PORT` (default 4750), `PLANC_XMSG_SYSTEM` (default 100, the measured machine
D100). The protocol on the socket is this library's own and nothing outside reads it
(`xmsg_wire.h` says so at the top). It is not the HDLC wire of XMSG between machines.

## 2. The routines

Written (the 15 the chat uses, and `XMPFCLS` and `XMPFSND` as small): `XMPFOPN XMPFCLS XMPOPNM XMPOPCN XMPINFC
XMPFGET XMPFREL XMPFWRI XMPFREA XMPFRCV XMPFMST XMPFSND XMPSEND XMPROUT XMPFP2M XMPFM2P XMPBLET`.
The other 37 of the 54 routines of `XMP-B02:IMPT` are NOT written, on purpose: a program that
calls one fails at link time, not at run time with an invented status.

## 3. Rules and where each comes from

Source codes: **G** the COSMOS Programmer Guide ND-60.164.3 as quoted in the NDInsight
repository (`Developer/Languages/Application/COSMOS-XMP-LIBRARY.md`, `SINTRAN/XMSG/DOC/XMSG-API.md`,
`PLANC-XMSG-*.md`); **C** a measurement recorded in the chat sources (CHATSV.PLNC, CHAT.PLNC,
"MEASURED on D100"); **R** the RetroIO repository (`src/RetroIO.Protocols.Xmsg`, read only);
**S** the run on real SINTRAN in `docs/chat/status.md`; **U** the unit test of this file.

| Rule | Source |
|---|---|
| Status 0 is OK; errors are positive from 16896 (`XMXKXXX`); an empty port is 16896 and not an error | G, C (CHATSV 7140) |
| A receive that gets a message returns 0 and the message type in the out-value | C ("SV: rcv st= 0 t= 2 len= 25") |
| The first port is number 4: the server printed `port 4 command 5 trunk 6` | S |
| The low word of a magic number is `(port << 7) | random`, port one-based and 9 bits, random 7 bits from the generator `seed * 5429 + 13849`, a draw of 0 or 127 not used | R (`XmsgPortWordAllocator.cs`, `XmsgRandomGenerator.cs`) |
| A string parameter of a letter has the parameter number negated in its number byte; every parameter starts on an even byte | G (XMSG-API 4.2), R (`XroutParameter.cs`), C (255 10 'CHAT-LOBBY') |
| A letter for XROUT: byte 0 serial, byte 1 service (65 = XSLET), bytes 2-3 length of the parameters, parameter 1 the port name, parameter 2 the system name (absent or empty: this system) | G, C (CHATSV 7340: `123 65 0 12 | 255 10 'CHAT-LOBBY'`) |
| XROUT forwards the WHOLE message, letter header included, to the port named in the letter, as type ROUTED (2), with the sender's own magic number; a connection port loses one seat | G, C (CHATSV 7330: seats went from 8 to 6 across two joins) |
| `XMPINFC` gives a seat back | G |
| A name that nobody has: the call is OK and the letter comes back to the sender, type ROUTED, with the error in byte 1 (`XRUNN`). The real client printed no error without a server, only "no room yet" | G (XMSG-API 4.1), S (stream of `ochat-start`) |
| A send to a port that is not there is OK and the message is dropped; with the secure option it comes back as type RETURN | G (XMSG-API 5), C (CHATSV 3790: a killed client gave neither error) |
| A task's ports are closed when the task ends | C (CHATSV 7222, "MEASURED on D100 2026-08-20") |
| `XMPFRCV` with the wake option arms a bell for each message that comes; the program's `TimeOut` ends at once with cause -1 | G (XFWAK), C (the server's doorbell) |
| `XMPFWRI`: displacement -1 appends; an odd displacement is rounded up and the byte skipped is a fill byte; the out-value is the number of bytes written | G (XMSG-API 3, XFWRI) |
| The remote port of a receive is a 16-bit hash of the sender's magic number; the full one comes from `XMPFMST` | C (CHATSV 7364) |
| `XMPSEND` makes the named message the current one and sends it; a message that was sent is not the program's any more | G, C (CHATSV 3752) |
| `XMPBLET`: serial, 65, length, parameter 1, parameter 2 if the system name is not empty; offSet is the length of the header (22 for `s-port` and `scholar`); errors are -1 | G (XMSG-API 4.2), U |
| No `ndxmsgd`: every call gives 16933 (`XMXENRU`, XMSG not running) | G (DEFS), C (CHATSV 7330), run on the host |

## 4. NOT MEASURED, and what the library does there

Each of these is a guess or a choice, not a fact; BUGS.md H9 holds them as one open item.

- Past the last seat: the joiner's letter comes back with `XRBUS` (30, "service busy"). The chat
  says the joiner is "turned away" (CHATSV 7066) and not how.
- Two ports with the same name when the open does not ask for a unique one: both exist, the first
  found gets the letters. The guide says a connection port may share load across ports of one name.
- `XMPFREA` for more than the message holds gives what there is (the guide's `XEITL`, 16926, may
  be what the real library gives). The chat asks for exactly the length of the message.
- The "port current" and the "task current" message are one here. A program with several ports
  could see a difference.
- The high word of a magic number (this library: the system number) and the third and fourth
  out-values of `XMPFM2P` (0 here).
- A negative number of seats in `XMPINFC` takes seats away down to 0.
- Message space (`XMXEMFL`) is a fixed 64 buffers and 32 KB a message.
- Everything between two machines: friend systems, the trunk, other XROUT services (names to
  magic numbers, route tables, tracing), privilege, drivers.
- The real library's CODE (`XMP-500-B02.NRF`, which is on the D: tree under ND) was not
  disassembled. Only what the chat sources recorded of it is followed.

## 5. Why the RetroIO C# was only half of the source

The task named it. It was read (path `RetroIO/src/RetroIO.Protocols.Xmsg` and `.X25`): it is the
HDLC and X.25 side - frames between machines, the XROUT message builder and the port word
allocator. The XMP API itself (what `XMPFGET` or `XMPFRCV` does) is not in it. So it gave three
facts (the string parameter number byte, the low word of a magic number, the generator) and the
API came from the NDInsight documents and the chat sources.
