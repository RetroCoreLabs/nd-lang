/*
 * nd500-splitseg - Split ND-500 a.out into PSEG and DSEG segments
 *
 * Based on NDIX-C splitseg tool (Release 3, @(#) splitseg.c 3.1 87/12/15)
 * Ported to PCC-ND500 toolchain with ANSI C modernizations
 *
 * Convert a BSD a.out file (OMAGIC 0407 format) into split I&D
 * PSEG and DSEG files for the Norsk Data ND-500 architecture.
 *
 * PSEG = Program Segment (instruction/text segment)
 * DSEG = Data Segment (initialized data + BSS)
 *
 * The ND-500 architecture uses separate instruction and data address spaces
 * (Harvard architecture style), requiring executable code and data to be
 * loaded into separate memory regions.
 *
 * Output files are padded to 2KB (2048 byte) boundaries using sparse file
 * technique to minimize actual disk usage while maintaining alignment.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>

/* ND-500 a.out format definitions */
#define OMAGIC 0407     /* Impure format - text not write-protected */
#define IMAGIC 0411     /* ND-500 specific format */
#define PAGE 2048       /* ND-500 page size (2KB) */
#define FNAMLEN 256     /* Maximum filename length */
#define BUFSIZE 512     /* Copy buffer size */

/* a.out header structure - ND-500 IMAGIC format (32 bytes total) */
struct exec {
    unsigned short  a_magic;    /* Magic number (16-bit) - offset 0 */
    unsigned short  a_pad;      /* Padding - offset 2 */
    unsigned int    a_text;     /* Size of text segment - offset 4 */
    unsigned int    a_data;     /* Size of initialized data - offset 8 */
    unsigned int    a_bss;      /* Size of uninitialized data - offset 12 */
    unsigned int    a_syms;     /* Size of symbol table - offset 16 */
    unsigned int    a_entry;    /* Entry point - offset 20 */
    unsigned int    a_trsize;   /* Text relocation size - offset 24 */
    unsigned int    a_drsize;   /* Data relocation size - offset 28 */
} __attribute__((packed));

/* Macro to check magic number - accept both OMAGIC and IMAGIC */
#define N_BADMAG(x) ((x).a_magic != OMAGIC && (x).a_magic != IMAGIC)

/* Macro to get text offset in file */
#define N_TXTOFF(x) (sizeof(struct exec))

/* Function prototypes */
static void pad(int fd, long actual, int padto);
static long copy_data(int fdi, int fdo, long n);
static void usage(const char *progname);

int main(int argc, char *argv[])
{
    struct exec hdr;
    char stem[FNAMLEN];
    char pseg_name[FNAMLEN];
    char dseg_name[FNAMLEN];
    int fda, fdt, fdd;
    ssize_t bytes_read;

    /* Check arguments */
    if (argc != 2) {
        usage(argv[0]);
        exit(1);
    }

    /* Open input a.out file */
    fda = open(argv[1], O_RDONLY);
    if (fda < 0) {
        fprintf(stderr, "nd500-splitseg: cannot open file '%s'\n", argv[1]);
        perror("nd500-splitseg");
        exit(1);
    }

    /* Read a.out header */
    bytes_read = read(fda, &hdr, sizeof(struct exec));
    if (bytes_read != sizeof(struct exec)) {
        fprintf(stderr, "nd500-splitseg: cannot read a.out header\n");
        close(fda);
        exit(1);
    }

    /* Check magic number - must be OMAGIC (0407) or IMAGIC (0411) */
    if (N_BADMAG(hdr)) {
        fprintf(stderr, "nd500-splitseg: bad magic number (0x%x)\n",
                hdr.a_magic);
        fprintf(stderr, "Expected OMAGIC (0407) or IMAGIC (0411)\n");
        fprintf(stderr, "Link with: ld -i -o output ...\n");
        close(fda);
        exit(1);
    }

    /* Show what format we're working with */
    if (hdr.a_magic == OMAGIC) {
        printf("Input format: OMAGIC (0407 octal = 0x%x)\n", OMAGIC);
    } else {
        printf("Input format: IMAGIC (0411 octal = 0x%x - ND-500 specific)\n", IMAGIC);
    }

    /* Construct output filenames */
    strncpy(stem, argv[1], FNAMLEN - 10);
    stem[FNAMLEN - 10] = '\0';

    snprintf(pseg_name, FNAMLEN, "%s.pseg", stem);
    snprintf(dseg_name, FNAMLEN, "%s.dseg", stem);

    /*
     * Create PSEG file (Program Segment - instruction/text)
     */
    fdt = open(pseg_name, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fdt < 0) {
        fprintf(stderr, "nd500-splitseg: cannot create '%s'\n", pseg_name);
        perror("nd500-splitseg");
        close(fda);
        exit(1);
    }

    printf("Creating PSEG (text segment): %s\n", pseg_name);
    printf("  Text size: %lu bytes\n", hdr.a_text);

    /* Seek to text segment in a.out file */
    if (lseek(fda, N_TXTOFF(hdr), SEEK_SET) < 0) {
        perror("nd500-splitseg: lseek text");
        close(fda);
        close(fdt);
        exit(1);
    }

    /* Copy text segment to PSEG file */
    copy_data(fda, fdt, hdr.a_text);

    /* Pad to 2KB boundary */
    pad(fdt, hdr.a_text, PAGE);

    close(fdt);
    printf("  PSEG created successfully\n");

    /*
     * Create DSEG file (Data Segment - initialized data + BSS)
     */
    fdd = open(dseg_name, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fdd < 0) {
        fprintf(stderr, "nd500-splitseg: cannot create '%s'\n", dseg_name);
        perror("nd500-splitseg");
        close(fda);
        exit(1);
    }

    printf("\nCreating DSEG (data segment): %s\n", dseg_name);
    printf("  Data size: %lu bytes\n", hdr.a_data);
    printf("  BSS size:  %lu bytes\n", hdr.a_bss);
    printf("  Total:     %lu bytes (0x%lx)\n",
           hdr.a_data + hdr.a_bss, hdr.a_data + hdr.a_bss);

    /* Seek to data segment in a.out file */
    if (lseek(fda, N_TXTOFF(hdr) + hdr.a_text, SEEK_SET) < 0) {
        perror("nd500-splitseg: lseek data");
        close(fda);
        close(fdd);
        exit(1);
    }

    /* Copy initialized data segment to DSEG file */
    copy_data(fda, fdd, hdr.a_data);

    /* Handle BSS (uninitialized data) */
    if (hdr.a_bss) {
        /* Use sparse file technique - seek ahead and write one byte */
        if (lseek(fdd, hdr.a_bss - 1, SEEK_CUR) < 0) {
            perror("nd500-splitseg: lseek bss");
            close(fda);
            close(fdd);
            exit(1);
        }
        /* Write null byte to extend file (sparse) */
        if (write(fdd, "", 1) != 1) {
            perror("nd500-splitseg: write bss");
            close(fda);
            close(fdd);
            exit(1);
        }
        /* Pad to 2KB boundary */
        pad(fdd, hdr.a_data + hdr.a_bss, PAGE);
    } else {
        /* No BSS, just pad data */
        pad(fdd, hdr.a_data, PAGE);
    }

    close(fdd);
    close(fda);

    printf("  DSEG created successfully\n");
    printf("\nSplit complete!\n");
    printf("  PSEG: %s (instruction segment)\n", pseg_name);
    printf("  DSEG: %s (data segment)\n", dseg_name);

    return 0;
}

/*
 * pad - Pad file to next page boundary using sparse file technique
 *
 * If the actual size is not aligned to padto boundary, this seeks to
 * the last byte of the next aligned boundary and writes one byte.
 * This creates a sparse file that claims the space but doesn't actually
 * allocate disk blocks for the padding zeros.
 */
static void pad(int fd, long actual, int padto)
{
    if (actual % padto) {
        /* Calculate next page boundary */
        long next_boundary = (((actual + padto - 1) / padto) * padto);

        /* Seek to last byte of boundary */
        if (lseek(fd, next_boundary - 1, SEEK_SET) < 0) {
            perror("nd500-splitseg: pad lseek");
            exit(1);
        }

        /* Write one byte to extend file */
        if (write(fd, "", 1) != 1) {
            perror("nd500-splitseg: pad write");
            exit(1);
        }
    }
}

/*
 * copy_data - Copy n bytes from input fd to output fd
 *
 * Returns: Total number of bytes copied
 */
static long copy_data(int fdi, int fdo, long n)
{
    char ibuf[BUFSIZE];
    long n_tot = 0;
    long remaining = n;
    ssize_t n_read, n_written;

    /* Copy in BUFSIZE chunks */
    while (remaining > 0) {
        size_t to_read = (remaining > BUFSIZE) ? BUFSIZE : remaining;

        n_read = read(fdi, ibuf, to_read);
        if (n_read <= 0) {
            if (n_read < 0) {
                perror("nd500-splitseg: read error");
            } else {
                fprintf(stderr, "nd500-splitseg: unexpected EOF after %ld bytes\n",
                        n_tot);
            }
            exit(1);
        }

        n_written = write(fdo, ibuf, n_read);
        if (n_written != n_read) {
            fprintf(stderr, "nd500-splitseg: write error after %ld bytes\n",
                    n_tot);
            perror("nd500-splitseg");
            exit(1);
        }

        n_tot += n_read;
        remaining -= n_read;
    }

    return n_tot;
}

/*
 * usage - Print usage information
 */
static void usage(const char *progname)
{
    fprintf(stderr, "nd500-splitseg - Split ND-500 a.out into PSEG and DSEG\n");
    fprintf(stderr, "\n");
    fprintf(stderr, "Usage: %s <a.out-file>\n", progname);
    fprintf(stderr, "\n");
    fprintf(stderr, "Creates two files:\n");
    fprintf(stderr, "  <a.out-file>.pseg - Program segment (text/instructions)\n");
    fprintf(stderr, "  <a.out-file>.dseg - Data segment (data + bss)\n");
    fprintf(stderr, "\n");
    fprintf(stderr, "Input file must be OMAGIC format (0407).\n");
    fprintf(stderr, "Link with: ld -i -o output ...\n");
    fprintf(stderr, "\n");
    fprintf(stderr, "Example:\n");
    fprintf(stderr, "  $ ld -i -e start -x -o kernel kernel.o\n");
    fprintf(stderr, "  $ %s kernel\n", progname);
    fprintf(stderr, "  Creates: kernel.pseg and kernel.dseg\n");
}
