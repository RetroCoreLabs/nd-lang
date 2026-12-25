# IN-HUFFMAN-D00 - pack and unpack a file

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none known.

**What it is for:** it packs a file into a smaller one (Huffman coding) and unpacks it again. Run
with no parameters it prints:

```
Usage: HUFFMAN <PACK/UNPACK> <from-file> <to-file> (<crypto-key>)
```

**Status in sintranx:** pack and unpack work: the unpacked file is byte for byte the same as the
original. Not compared with real SINTRAN III. The crypto key was not tried.

## Where it is

In the test root as `(SYSTEM)IN-HUFFMAN-D00:PROG`.

## Pack and unpack

`HTEST:SYMB` here is a 3-line text file of 108 bytes.

```
@(SYSTEM)IN-HUFFMAN-D00 PACK HTEST:SYMB "HPACK:DATA"
29 patterns. 1 pages.  Reduction=8%  wait ...
@(SYSTEM)IN-HUFFMAN-D00 UNPACK HPACK:DATA "HBACK:SYMB"
0 pages restored.
@
```

The quotes make the output file new. `HPACK:DATA` was 106 bytes, and `HBACK:SYMB` was 108 bytes,
the same bytes as `HTEST:SYMB`.

## Things to know

- UNPACK prints `0 pages restored.` even though the whole file came back. Whether real SINTRAN III
  prints the same is not known.
