# nd100-mkfs (DEPRECATED)

> **This tool is deprecated.** Use [nd-bsd mkfs](https://github.com/your-repo/nd-bsd) instead.

`mkboot` creates raw bootable SMD disk images without a filesystem. It has been
fully superseded by the nd-bsd `mkfs` tool, which creates proper BSD-compatible
filesystem images with the same boot chain plus:

- Superblock, inodes, directories, and free block list
- Named files (kernel stored as `unix` in root directory)
- 3-stage boot chain (boot block -> /boot -> kernel)
- Companion tools: `dumpfs`, `icheck`, `fsck`

## Migration

Replace `mkboot` invocations:

```bash
# Old (nd100-mkfs):
mkboot -o disk.img build/boot.out build/payload.out

# New (nd-bsd mkfs):
mkfs -b build/boot.out -l build/loader.out -k build/kernel.out -o disk.img
```

The nd-bsd boot chain uses a filesystem-aware stage 2 loader (`/boot`) that
reads the superblock and locates the kernel by filename, replacing the fixed
sector-4 convention used by `mkboot`.

## Original Documentation

The SMD controller protocol and boot block documentation has been preserved
in `docs/smd-boot-system.md`.
