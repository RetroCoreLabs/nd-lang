# ND-100 SMD Boot System

## Overview

The SMD boot system provides a mechanism to boot ND-100 programs from
an emulated SMD (Storage Module Drive) disk. It consists of:

- **boot.s** - ND-100 assembly boot block loaded at address 0
- **mkboot** - Host tool that creates bootable SMD disk images
- **Makefile** - Build system with emulator test integration

The emulator's SMD bootstrap mechanism loads 4 sectors (2048 words)
from LBA 0 to physical address 0, then starts execution at address 0.
The boot block reads a payload from disk and jumps to it.


## Disk Image Layout

```
Sector  Word Addr  Contents
------  ---------  ----------------------------------
0       0000-0777  Boot block (loaded by microcode, 512 words)
1       1000-1777  Disk label (2.11BSD disklabel, LABELSECTOR=1)
2       2000-2777  Superblock (SBLOCK=2)
3..N    3000+      Inode table, then data blocks
```

- Each sector = 1024 bytes = 512 words
- Microcode loads only sector 0 (512 words)
- Stage 1 boot reads filesystem to find and load /boot
- nd100-disklabel tool writes/reads labels at sector 1


## SMD Controller IOX Protocol

The SMD disk controller uses IOX (I/O Execute) instructions at
base address 01540. All values are in octal unless noted.

### Register Addresses

| IOX Addr | Register            | Direction | Notes                          |
|----------|---------------------|-----------|--------------------------------|
| 01541    | Core Address        | Write     | Flip-flop: 1st=HI8, 2nd=LO16  |
| 01543    | Block Address I/II  | Write     | Mux bit selects I vs II        |
| 01544    | Status Register     | Read      | Also resets flip-flops         |
| 01545    | Control Word (CWR)  | Write     | Command register               |
| 01547    | Word Counter        | Write     | Flip-flop: 1st=HI8, 2nd=LO16  |

### Flip-Flop Registers (Core Address and Word Counter)

These registers are 24-bit, loaded in two writes via a flip-flop:

1. **First write** = HIGH 8 bits (bits 23-16)
2. **Second write** = LOW 16 bits (bits 15-0)

The flip-flop is reset by:
- Reading the status register (IOX 01544)
- Device clear (CWR bit 4)
- Transfer completion

**Important:** Always read status before loading these registers
to ensure the flip-flop is in the correct state.

### Block Address Registers

Block Address uses a mux bit (CWR bit 15) to select which register
is loaded when writing to IOX 01543:

- **CWR bit 15 = 0**: Block Address I = `(head << 8) | sector`
- **CWR bit 15 = 1**: Block Address II = `cylinder`

### Control Word Register (IOX 01545)

| Bit(s) | Value  | Function                     |
|--------|--------|------------------------------|
| 2      | 004    | Active / GO                  |
| 4      | 020    | Device Clear                 |
| 11-14  | -      | Operation (0=read, 1=write)  |
| 15     | 100000 | Register mux select          |

### Status Register (IOX 01544)

| Bit | Value | Meaning           |
|-----|-------|--------------------|
| 2   | 004   | Active (transfer in progress) |
| 4   | 020   | Hardware error     |

### SMD Read Sequence

The boot block performs an SMD DMA read in this order:

```
1.  Device clear:    saa 020 / iox 01545
2.  Reset flip-flops: iox 01544
3.  Block Addr I:    A = (head<<8)|sector / iox 01543
4.  Set mux bit:     lda cwr_mux / iox 01545
5.  Block Addr II:   A = cylinder / iox 01543
6.  Clear mux bit:   saa 0 / iox 01545
7.  Reset flip-flops: iox 01544
8.  Core Addr HI:    saa 0 / iox 01541
9.  Core Addr LO:    lda addr / iox 01541
10. Word Count HI:   saa 0 / iox 01547
11. Word Count LO:   lda count / iox 01547
12. GO (M0 Read):    saa 04 / iox 01545
13. Poll status until bit 2 clears
14. Check bit 4 for errors
```


## Byte Order

The a.out16 object format and SMD disk images use different byte orders:

- **a.out16 files** (from linker): little-endian (LSB at lower offset)
- **SMD disk images** (for emulator): big-endian (MSB at lower offset)

The mkboot tool handles this conversion when writing the disk image.


## Boot Block (boot.s)

### Execution Flow

1. `PIOF` - Disable memory management and interrupts
2. Print "Boot" via console IOX 0305/0306
3. Perform SMD DMA read (see sequence above)
4. Poll until transfer completes
5. Check for hardware errors
6. Print "OK" on success (or "E!" on error)
7. Jump to payload entry point

### Patchable Parameters

These symbols are exported as globals and patched by mkboot
via symbol table lookup:

| Symbol           | Default | Description                    |
|------------------|---------|--------------------------------|
| param_load_addr  | 04000   | DMA target word address        |
| param_word_count | 0       | Words to read (patched)        |
| param_entry      | 04000   | Jump target after load         |
| param_sector     | 4       | Starting disk sector           |
| param_head       | 0       | Starting head                  |
| param_cyl        | 0       | Starting cylinder              |

### Console I/O

The boot block includes a `putch` subroutine using the console IOX:

- **IOX 0306**: Read output status (bit 3 = terminal ready)
- **IOX 0305**: Write character from A register

Called via `jpl putch` (uses L register for return address).

### Bit Testing Pattern

The ND-100 BSKP instruction only tests status register bits.
For testing bits in general registers, the boot block uses the
RAND+SKP pattern:

```asm
    iox 01544       # A = status register
    copy sa dd      # D = saved status
    saa 04          # A = bit mask
    rand sd da      # A = status & mask
    skp da eql      # skip if A == 0 (bit clear)
    jmp poll        # bit set, keep polling
```

SKP conditions:
- `eql` = skip if A == 0 (Z flag set)
- `ueq` = skip if A != 0 (Z flag clear, "unequal")


## mkboot Host Tool

### Usage

```
mkboot [-o disk.img] [-T addr] boot.out payload.out
```

| Option    | Default    | Description                        |
|-----------|------------|------------------------------------|
| -o file   | disk.img   | Output SMD disk image path         |
| -T addr   | (from ELF) | Override payload load address (octal) |

### How It Works

1. Read boot.out (a.out16 LE) - extract text+data, verify <= 2048 words
2. Read payload.out (a.out16 LE) - extract text+data, get entry point
3. Look up `param_*` symbols in boot.out's symbol table
4. Round payload word count up to sector boundary (512 words)
5. Patch `param_word_count` and `param_entry` in boot block image
6. Write boot block to sectors 0-3 as big-endian words
7. Write payload text+data to sectors 4+ as big-endian words
8. Pad image to at least one track (18 sectors)

### Sector Alignment Requirement

The emulator's SMD DMA calculates block count as:

```
blockCounter = (wordCount * 2) / blockSizeBytes
```

where `blockSizeBytes = 1024`. Integer division means a word count
that doesn't fill a complete sector will read 0 blocks. Therefore
mkboot always rounds the word count up to the next multiple of 512.

### a.out16 File Format

The a.out16 header is 16 bytes (8 words), little-endian:

| Offset | Field    | Description          |
|--------|----------|----------------------|
| 0      | a_magic  | Magic number (0407)  |
| 2      | a_text   | Text segment (words) |
| 4      | a_data   | Data segment (words) |
| 6      | a_bss    | BSS segment (words)  |
| 8      | a_syms   | Symbol table (words) |
| 10     | a_entry  | Entry point address  |
| 12     | a_zp     | Zero-page size       |
| 14     | a_flag   | Flags                |

Symbol table entries are 8 bytes each:

| Offset | Size | Field   | Description          |
|--------|------|---------|----------------------|
| 0      | 4    | n_strx  | String table index   |
| 4      | 2    | n_type  | Symbol type          |
| 6      | 2    | n_value | Symbol value (addr)  |


## Disk Geometry

Default SMD disk (75MB):

| Parameter       | Value |
|-----------------|-------|
| Heads           | 5     |
| Sectors/track   | 18    |
| Cylinders       | 823   |
| Bytes/sector    | 1024  |
| Words/sector    | 512   |
| Total capacity  | ~75MB |


## Building and Testing

### Prerequisites

- ND-100 cross-toolchain (compiler, assembler)
- nd100-ld linker (built from nd100-tools/nd100-ld/)
- nd100-libc (built from nd100-tools/nd100-libc/)
- nd100x emulator

### Build

```sh
cd toolchain/nd100/nd100-tools/nd100-mkfs
make            # builds mkboot and boot.out
```

### Test

```sh
make test       # builds libc, compiles test payload, creates image, runs emulator
```

Expected output:

```
Boot
OK
Hello from SMD boot!
```

### Inspect Artifacts

```sh
# View boot block symbols
../nd100-dump/nd100-dump -s build/boot.out

# View payload header
../nd100-dump/nd100-dump -h build/test.out

# Inspect SMD image bytes
xxd build/test.img | head -20
```


## File Structure

```
nd100-mkfs/
    Makefile                Build system
    boot/
        boot.s              ND-100 assembly boot block
    src/
        mkboot.c            Host tool: create bootable SMD images
    tests/
        test_hello.c        Test payload (prints message and halts)
    docs/
        smd-boot-system.md  This document
    build/                  Build output (generated)
        boot.o              Assembled boot block object
        boot.out            Linked boot block executable
        test.i              Preprocessed test payload
        test.s              Compiled test assembly
        test.o              Assembled test object
        test.out            Linked test executable
        test.img            Bootable SMD disk image
```
