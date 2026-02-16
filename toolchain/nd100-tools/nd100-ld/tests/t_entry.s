# t_entry.s - Test -e flag for custom entry point
.text
.globl start
.globl _myentry
start:
    halt
_myentry:
    halt
