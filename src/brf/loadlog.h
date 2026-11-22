/*
 * loadlog.h - the load address of a unit, read off the console text of the BRF-LINKER.
 *
 * Measured (docs/measurements/nd100-debug-path-2026-11-21.md section 2, BRF-LINKER-C01): after
 * every LOAD the linker prints "FREE: P lo-hi", lo and hi in octal, the first and the last free
 * word of the program area; it prints it also when the lists are off. The next unit is loaded
 * at lo: for N100A, "LOAD N100A" then "FREE: P 001241-177777", and the library that was loaded
 * next has its first entry (5UTBY) at 1241. The first unit is loaded at 0: no FREE line stands
 * in front of its LOAD.
 */
#ifndef NDBRF_LOADLOG_H
#define NDBRF_LOADLOG_H

/**
 * @brief The load address of the unit loaded by the line "Brl: LOAD NAME" of a load log: the
 *        lo of the last "FREE: P lo-hi" line in front of that line, 0 when there is none.
 * @param log   the console text of the load (lines end with a line feed; carriage returns are
 *              allowed)
 * @param name  the name the LOAD command gives, as typed (SINTRAN upper case)
 * @param base  out: the load address, in words
 * @return 0 when the LOAD line was found, -1 when it was not or a FREE line in front of it
 *         cannot be read.
 */
int brf_load_base(const char *log, const char *name, unsigned *base);

#endif /* NDBRF_LOADLOG_H */
