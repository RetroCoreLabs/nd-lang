# CHAT, CHATMON, CHATUI, TESTUI on the ND-500: re-measured (PLAN row D18)

Measured 2026-10-18 on a fresh build of the tree (Debug, WSL), with the gates run by
`tools/run-gates.sh` (the real PLANC-500 G objects in `tests/bytes/golden`, the real linker's domains in
`tests/ndlink`).

| Program | `bytes_nd500` (object) | `domains_nd500` (whole domain file) |
|---|---|---|
| `CHAT` | match (line in `tests/bytes/MATCH`) | the real linker's file, every byte (6 356 084 bytes) |
| `CHATMON` | match | in the 439 domains that are the real file |
| `CHATUI` | match | same |
| `TESTUI` | match | same |

`domains_nd500` said: 439 domains from our whole chain are the real file, 0 open, 7 refused by planc
(PKA01, AE17, AE19, MJ03, MJ05, MJ06, PKM09; none of them is one of the four programs), 0 failed,
0 not run. `unit`: 202 cases, 202 passed. `ctest -E "npl|mac|e2e_nd100"`: 22 of 22 passed.

Result: all four give the real object. No code was changed and no place is named in `BUGS.md` for them.
The chat sources are compiled only as test input; nothing of ndlibxmsg, ndxmsgd or XMP was touched.
