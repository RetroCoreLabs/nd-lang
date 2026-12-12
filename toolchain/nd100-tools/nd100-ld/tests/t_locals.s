# t_locals.s - Local vs global symbol test
# Has both local and global symbols.
# Executable output should only contain global symbols.
# -s should strip all symbols.
.text
.globl start
.globl _myglobal
start:
    halt
_myglobal:
    halt
local_helper:
    halt
