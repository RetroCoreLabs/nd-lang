# Example 04: C Math

Compiles a small K&R C program to ND-500 assembly and assembles it to an object file.

## math.c

```c
// K&R style add
int add(a, b)
int a;
int b;
{
    return a + b;
}

// sub function
int sub(a,b)
int a;
int b;
{
  return a-b;
}

// Main
main()
{
    int a, b, c, d;
    char buf[32];
    int i, n;
    int x,y;

    a = 12;
    b = 5;
    c = a * b + 7;
    d = c - a / 2;

    /* convert integer to string manually */
    i = 0;
    if (d == 0)
        buf[i++] = '0';
    else {
        n = d;
        if (n < 0) {
            buf[i++] = '-';
            n = -n;
        }
        /* store digits in reverse order */
        {
            char tmp[16];
            int j = 0;
            while (n > 0) {
                tmp[j++] = '0' + (n % 10);
                n /= 10;
            }
            while (j > 0)
                buf[i++] = tmp[--j];
        }
    }
    buf[i++] = '\n';

    x = add(5,7);
    y = sub(x,2);

    /* write result to stdout (file descriptor 1) */
    write(1, buf, i);
}
```

`main` computes `d = (12 * 5 + 7) - 12 / 2`, turns it into decimal text in `buf`, calls `add` and
`sub`, and calls `write`. There is no C library in this repository, so `_write` stays undefined.

`math.s` in this directory is the compiler output checked into git (its first line is
`# pcc2 : Version: 3.4`).

## Building by hand

From `examples/04-c-math/`, after `make all` in the repo root:

```bash
../../bin/nd500-cc -S math.c              # writes math.s
../../bin/nd500-as math.s -o math.o
../../bin/nd500-dump -a math.o
../../bin/nd500-dis -x math.o
```

With `-S` the driver writes `<source name>.s` in the current directory; `-o` is used only for the
link step (`src/compiler/driver/cc.c`, the `case 'o'` and `sflag` handling). The driver finds its
passes (`nd500-cpp`, `nd500-cc1`, `nd500-cc2`, `nd500-as`, `nd500-ld`) through paths into the repo
`bin/` that are compiled in (`src/compiler/driver/Makefile`, `PASS_CFLAGS`), so nothing has to be
installed.

Linking needs an entry point (`-e _main`) and a definition of `_write`. Nothing in the repository
defines `_write`, so this link is expected to report it as undefined (not run):

```bash
../../bin/nd500-ld -e _main math.o -o math
```

## Makefile targets

| Target | What it does |
|--------|--------------|
| `all` (default) | `math.c` -> `math.s` -> `math.o` |
| `compile` | `all`, then `nd500-dump -h` and `nd500-dis` of `math.o` |
| `test` | `compile` plus a file list |
| `demo` | `test`, then the first 30 lines of `math.s` |
| `try-link` / `math` | `nd500-ld -e _main math.o -o math`, and an explanation when it fails |
| `asm` | assemble `math.s` and show header and disassembly |
| `clean` | removes `math.o`, `math` and `math.s` (`math.s` is tracked in git) |

The Makefile calls the compiler as `../../bin/cc` (`CC = ../../bin/cc`). The build installs it as
`bin/nd500-cc`; no Makefile creates `bin/cc`. Either run `make CC=../../bin/nd500-cc` or create the
link `ln -s nd500-cc bin/cc` in the repo root.

The targets `info`, `install-pcc` and `try-compile` and the Makefile header comment describe an old
setup in which the driver looked for its passes in `/lib/pcc1` and `/lib/pcc2`. That no longer
applies, and `install-pcc` (which runs `sudo ln -sf ... /lib/pcc1`) is not needed.
