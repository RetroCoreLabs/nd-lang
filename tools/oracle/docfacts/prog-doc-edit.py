#!/usr/bin/env python3
# prog-doc-edit.py - one-time editor of the doc-fact work of 2026-10-12 (docs/ndlink/measurements.md section 17): applies the
# corrections of header words 6 and 7 (BRF-LINKER C01 PROGRAM-INFORMATION / COPY-PROGFILE
# measurements) to NDInsight's prog-fileformat.md. Every replacement asserts that its old text is
# there exactly once. Not a check; kept so the edit can be read and repeated on a fresh copy.
#   prog-doc-edit.py PATH/prog-fileformat.md
import sys

p = sys.argv[1]
s = open(p, encoding="utf-8").read()


def rep(old, new):
    global s
    assert s.count(old) == 1, old[:60]
    s = s.replace(old, new)


rep("| Header              | `0x00000`           | block 0, words 0..6       | Always                                          |",
    "| Header              | `0x00000`           | block 0, words 0..7       | Always                                          |")
rep("| Data-bank-copy area | `0x40000`           | block 0o1000, word 0      | `*DATA-BANK-COPY` was used (header word 6 != 0)  |",
    "| Debug area (earlier called data-bank-copy) | `0x40000` | block 0o1000, word 0 | header word 7 != 0 (a debug part was saved)  |")
rep("""> **INFERRED** for the data-bank-copy region from a single sample
> (`xmsg-fido-l03.prog`).""",
    """> **INFERRED** for the data-bank-copy region from a single sample
> (`xmsg-fido-l03.prog`). The real BRF-LINKER C01 calls this region the **debug** part, see
> section 2.3 (checked 2026-10-12).""")
rep("""The header is **7 16-bit words, big-endian**, at file offset 0. The 7-word
length is verified directly from NPL source:""",
    """The header is **8 16-bit words, big-endian**, at file offset 0 (section 2.3: the real
BRF-LINKER C01 reads eight). The monitor's `RECOVER` reads only the first 7 of them, which is
verified directly from NPL source:""")
rep("""| 6    | `0x0C`      | Data-bank-copy last address (inclusive)       | `0` if `*DATA-BANK-COPY` was not used. **INFERRED**         |""",
    """| 6    | `0x0C`      | Debug first address                           | `0` in every file looked at but one. Printed by BRF-LINKER as `Debug` first |
| 7    | `0x0E`      | Debug last address (inclusive)                | `0` if there is no debug part. Printed by BRF-LINKER as `Debug` last. Earlier (wrongly placed at word 6) called "data-bank-copy last address" |""")
rep("""### 2.1 The 7th word and `2BDBRECOVER`

The 7th header word (byte offset `0x0C`) is the most interesting.""",
    """### 2.1 The 7th word and `2BDBRECOVER`

(Corrected 2026-10-12, see 2.3: the word described here, `0x346c` in `xmsg-fido-l03.prog`, is the
**eighth** header word, byte offset `0x0E`; the word at `0x0C` is the debug first address.)
The 7th header word (byte offset `0x0C`) is the most interesting.""")
rep("""### 2.2 Why no second header at 0x20000""",
    """### 2.3 Header words 6 and 7 as the real BRF-LINKER reads them (checked 2026-10-12)

SINTRAN III on nd100x, BRF-LINKER C01, command `PROGRAM-INFORMATION name`. It prints
`Start, Restart` (words 0, 1), `Program` (words 2, 3), `Data` (words 4, 5, `177777B - 000000B` when
there is no bank 2) and **`Debug` (words 6, 7)**, each as first - last in octal.

- `xmsg-fido-l03.prog` (words `0000 346C` at `0x0C`): `Debug : 000000B - 032154B`. The same file
  with `346C` moved to `0x0C` and `0000` put at `0x0E`: `Debug : 032154B - 000000B`. So the last
  address is the word at byte `0x0E`, not `0x0C`.
- `COPY-PROGFILE FROM,TO,<include debug>,<include link>`: with debug `YES` the copy of
  `xmsg-fido-l03.prog` is the same file byte for byte (290816 bytes, header words kept); with debug `NO`
  it is 79872 bytes, the header words 6 and 7 are `0000 0000` and the part at `0x40000` is gone. The
  tool therefore sees that part as the debug part. Nothing in this run shows it is a copy of
  the data bank; `*DATA-BANK-COPY` (ND-60.066.04) may or may not write the same slot, which was not
  checked (NRL is not on the pack).
- A program made by BRF-LINKER itself: `DEBUG-MODE EXTENDED` while loading `HELLO.BRF` gives
  header words 6, 7 = `0000 0002`, a file of 264192 bytes (`0x40800`: one page at `0x40000`), and
  the first bytes at `0x40000` are `0000 013B 0000 0441 FFFF 0000 0000 0000`. `DEBUG-MODE ON` and
  `OFF` give `0000 0000` and a file of 4096 bytes.
- The monitor does not need the part, or the two words, to start a one-bank program: four copies
  of the `EXTENDED` program (words 6, 7 set to 0; the part at `0x40000` zeroed; the file cut off at
  `0x40000`; word 7 = `077777`) all started and printed `HELLO, WORLD`.

### 2.2 Why no second header at 0x20000""")
rep("""### 3.3 Data-bank-copy area

- Present iff `header[6] != 0`.""",
    """### 3.3 Data-bank-copy area (the debug part, see 2.3)

- Present iff `header[7] != 0` (word 7, byte `0x0E`; corrected 2026-10-12).""")
rep("""- Length: `(header[6] + 1)` words. **INFERRED**, see section 2.1.""",
    """- Length: `(header[7] + 1)` words (words 6 and 7 are the debug first and last address, so
  the length is `header[7] - header[6] + 1` when word 6 is not 0). The part is written in whole
  pages: bytes behind the stated length, up to the end of the last page, are **not** zero padding (section 4.4).""")
rep("""  data-bank-copy region is signalled exclusively by `header[6]`.""",
    """  data-bank-copy region is signalled exclusively by `header[7]`.""")
rep("""| 6    | `0x0000` | 0          | No data-bank-copy        |""",
    """| 6, 7 | `0x0000` | 0          | No debug / data-bank-copy part |""")
rep("""| 6    | `0x0000` | 0        | No data-bank-copy    |""",
    """| 6, 7 | `0x0000` | 0        | No debug / data-bank-copy part |""")
rep("""| 6    | `0x0000` | 0        | No data-bank-copy |""",
    """| 6, 7 | `0x0000` | 0        | No debug / data-bank-copy part |""")
rep("""| 6    | `0x346c` | 032154   | Data-bank-copy last address               |""",
    """| 6    | `0x0000` | 0        | Debug first address (earlier left out)    |
| 7    | `0x346c` | 032154   | Debug last address (earlier called data-bank-copy last address, at word 6) |""")
rep("""= `0x68da` bytes from file offset `0x40000`. The remainder of the
`0x7000`-byte tail region is zero sector padding.""",
    """= `0x68da` bytes from file offset `0x40000`. The remainder of the
`0x7000`-byte tail region is **not** zero: in this file every 512-byte block of it holds non-zero bytes
(e.g. at `0x46c00`), and COPY-PROGFILE of BRF-LINKER C01 keeps all of it (section 2.3). The tool writes the
part in whole pages; what the bytes behind the stated length are, is not known.""")
rep("""the data-bank-copy region is signalled only by the non-zero word 6.""",
    """the data-bank-copy region is signalled only by the non-zero word 7.""")
rep("""read 7 big-endian 16-bit words from file offset 0 -> header[0..6]""",
    """read 8 big-endian 16-bit words from file offset 0 -> header[0..7]""")
rep("""dbc_last = header[6]""", """dbc_first = header[6]
dbc_last = header[7]""")
rep("""2. Confirmation that header word 6 is exactly the data-bank-copy last
   address. This is currently inferred from one sample.""",
    """2. Whether the part at `0x40000` is a copy of the data bank at all: the real
   BRF-LINKER C01 names header words 6 and 7 `Debug` (section 2.3). That the last address is
   word 7, not word 6, is verified.""")
open(p, "w", encoding="utf-8").write(s)
print("ok")
