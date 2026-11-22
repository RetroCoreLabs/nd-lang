# 19. Files

## What you will learn

- how to open, write, read and close a file with `OPEN`, `OUTPUT`, `INPUT` and `CLOSE`;
- that SINTRAN does not make a file when you open it, and how to make one;
- what a failed open does, and the codes that came back;
- how to read to the end of a file;
- the access codes that were run: write, append, read, random;
- records at random places, `BLOCKSIZE` and `FILESIZE`;
- the same work with monitor calls;
- the two places where the two machines this chapter was run on do not agree.

Chapter 4 used `OUTPUT(1, ...)` and `INPUT(1, ...)`. File number 1 is the terminal. Every
other file number comes from `OPEN` (RM 9.4). Chapter 18 introduced `MONITOR_CALL`, which
this chapter needs once to make a file.

## How the programs were run

Every program was compiled and linked by the real PLANC-500 G tool chain, with the Monitor
Call Package installed (the same set-up as chapter 18, `needs=moncalls`). They were run
twice:

- on nd500x, the emulator of the ND-500 CPU, which answers the monitor calls itself. The
  files are ordinary files in the folder of user `GUEST`;
- under SINTRAN III, booted in the nd100x emulator, with the work user `LANE2`
  (`tools/image/lane2-probes.sh`).

No real Norsk Data machine was used. The programs have the same output on both runs, except
`T1905` and `T1907`. For those two the output shown is the one from SINTRAN III, and the
difference is written down in the section on each and in `BUGS.md` B10.

The programs leave their files behind (`T19DATA:DATA` and so on). Each one is written so that
it gives the same output the first time, when the file is not there, and the second time,
when it is.

## Make, write, close, read

<!-- file: ch19/T1901.PLNC -->
```text
MODULE filebasic
INTEGER ARRAY : stack(0:300)
INTEGER : f, g
INTEGER4 : zero := 0
BOOLEAN : failed
BYTES : line(1:40)
PROGRAM : main
  INISTACK stack
  ON ROUTINEERROR DO
    TRUE =: failed
  ENDON
  FALSE =: failed
  OPEN(f,'W','T19DATA','DATA')          % open for writing
  IF failed THEN                        % no such file yet: make it, then open again
    FALSE =: failed
    MONITOR_CALL('CreateFile','T19DATA:DATA',zero,zero)
    OPEN(f,'W','T19DATA','DATA')
  ENDIF
  OUTPUT(f,'A','first line$')           % the $ ends a line, as on the terminal
  OUTPUT(f,'A','second line$')
  OUTPUT(f,'I6',12345)
  OUTPUT(f,'A','$')
  CLOSE(f)
  OPEN(g,'R','T19DATA','DATA')          % open for reading
  INPUT(g,'A40',line)
  OUTPUT(1,'A','[') ; OUTPUT(1,'A',line) ; OUTPUT(1,'A',']$')
  INPUT(g,'A40',line)
  OUTPUT(1,'A','[') ; OUTPUT(1,'A',line) ; OUTPUT(1,'A',']$')
  INPUT(g,'I6',f)
  OUTPUT(1,'A','number ') ; OUTPUT(1,'I6',f) ; OUTPUT(1,'A','$')
  CLOSE(g)
ENDROUTINE
ENDMODULE
```

<!-- file: ch19/T1901.diag -->
```text
     34 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch19/T1901.out -->
```text
[first line                              ]
[second line                             ]
number  12345
```

The parts:

- `OPEN(f, 'W', 'T19DATA', 'DATA')` has four parameters: a place for the file number, the
  access code, the file name and the file type. `f` is set by the call. After this, `f` is
  what you give to `OUTPUT`, `INPUT` and `CLOSE` in place of the 1 of the terminal.
- `'W'` means: write from the start. It is the **open that fails** when the file is not
  there. In this program the handler sets `failed`, the program makes the file with
  `MONITOR_CALL('CreateFile', ...)` and opens again. `CreateFile` (call 221B) takes the name
  with its type, `'T19DATA:DATA'`, and two whole numbers of four bytes (`INTEGER4`): where to
  put the file and how many pages. Both are 0 here. The number 0 was enough to make a file
  that could be written and read (not looked up in the manual). In `T1905` below the page
  count is 1.
- `OUTPUT(f, 'A', 'first line$')` writes the text, and the `$` is a line end, as on the
  terminal. In the file the line end is two characters, carriage return and line feed (13
  and 10). `T1903` shows that by the size of the file.
- `OUTPUT(f, 'I6', 12345)` writes the number in a field of 6, `  12345`, with every format of
  chapter 4.
- `INPUT(g, 'A40', line)` reads one line into `line`, up to 40 characters. The line end is
  not part of the text. The next `INPUT` starts after it. `'I6'` reads a whole number from
  the next line; the blanks in front are part of the field and do not count.
- `CLOSE(f)` ends the connection between the file number and the file.

## When the open does not work

<!-- file: ch19/T1902.PLNC -->
```text
MODULE filefail
INTEGER ARRAY : stack(0:300)
INTEGER : f
BOOLEAN : failed
ROUTINE VOID,VOID (BYTES, BYTES) : try(access, name)
  ON ROUTINEERROR DO
    TRUE =: failed
    OUTPUT(1,'A','  refused, code') ; OUTPUT(1,'I4',ERRCODE)
  ENDON
  FALSE =: failed
  OUTPUT(1,'A','OPEN ') ; OUTPUT(1,'A',access) ; OUTPUT(1,'A',' ') ; OUTPUT(1,'A',name)
  OPEN(f,access,name,'DATA')
  IF NOT failed THEN
    OUTPUT(1,'A','  opened')
    CLOSE(f)
  ENDIF
  OUTPUT(1,'A','$')
ENDROUTINE
ROUTINE VOID,VOID : nohandler
  OPEN(f,'R','T19NONE','DATA')
  OUTPUT(1,'A','not reached$')
ENDROUTINE
ROUTINE VOID,VOID : withhandler
  ON ROUTINEERROR DO
    OUTPUT(1,'A','handler: code') ; OUTPUT(1,'I4',ERRCODE) ; OUTPUT(1,'A','$')
  ENDON
  OPEN(f,'R','T19NONE','DATA')
  OUTPUT(1,'A','after the open$')
ENDROUTINE
PROGRAM : main
  INISTACK stack
  try('R','T19NONE')
  try('W','T19NONE')
  try('Q','T19DATA')
  nohandler
  OUTPUT(1,'A','back in main$')
  withhandler
  OUTPUT(1,'A','back in main again$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch19/T1902.diag -->
```text
     41 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch19/T1902.out -->
```text
OPEN R T19NONE  refused, code  46
OPEN W T19NONE  refused, code  46
OPEN Q T19DATA  refused, code  68
back in main
handler: code  46
after the open
back in main again
```

- Opening a file that is not there fails, for reading (`'R'`) and for writing (`'W'`). The
  code in `ERRCODE` is 46. (That 46 is the SINTRAN code for "no such file" is from the notes
  of earlier work in this repository; the manual of the codes was not read for this chapter.)
- An access code that does not exist, `'Q'` here, fails with 68.
- This is a failing standard routine like any other (chapter 11). Without a handler, the
  routine that made the call **ends at the call** and the caller goes on: `nohandler` did
  not print "not reached", and "back in main" came next. With a handler, the handler runs and
  the routine goes on at the next statement: `withhandler` printed "after the open".
- The file number is not set by a failed open. A program that goes on and uses it would
  use a number that was never opened.

## Reading to the end

<!-- file: ch19/T1903.PLNC -->
```text
MODULE fileend
INTEGER ARRAY : stack(0:300)
INTEGER : f, n, count
INTEGER4 : zero := 0, fsize
BOOLEAN : failed, done
BYTES : line(1:40)
PROGRAM : main
  INISTACK stack
  ON ROUTINEERROR DO
    TRUE =: failed
  ENDON
  FALSE =: failed
  OPEN(f,'W','T19TEXT','DATA')
  IF failed THEN
    FALSE =: failed
    MONITOR_CALL('CreateFile','T19TEXT:DATA',zero,zero)
    OPEN(f,'W','T19TEXT','DATA')
  ENDIF
  OUTPUT(f,'A','first line$')
  OUTPUT(f,'A','a, b, c$')
  OUTPUT(f,'A','$')
  OUTPUT(f,'A','last$')
  CLOSE(f)
  OPEN(f,'R','T19TEXT','DATA')
  FILESIZE(f) =: fsize
  OUTPUT(1,'A','the file holds') ; OUTPUT(1,'I4',fsize) ; OUTPUT(1,'A',' bytes$')
  ON ROUTINEERROR DO
    OUTPUT(1,'A','end of the file, code') ; OUTPUT(1,'I4',ERRCODE) ; OUTPUT(1,'A','$')
    TRUE =: done
  ENDON
  FALSE =: done
  0 =: count
  DO WHILE NOT done
    '                                        ' =: line
    INPUT(f,'A40',line) =: n
    IF NOT done THEN
      count + 1 =: count
      OUTPUT(1,'I2',count) ; OUTPUT(1,'I3',n) ; OUTPUT(1,'A',' [') ; OUTPUT(1,'A',line) ; OUTPUT(1,'A',']$')
    ENDIF
  ENDDO
  CLOSE(f)
ENDROUTINE
ENDMODULE
```

<!-- file: ch19/T1903.diag -->
```text
     44 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch19/T1903.out -->
```text
the file holds  29 bytes
 1 10 [first line                              ]
 2  7 [a, b, c                                 ]
 3  0 [                                        ]
 4  4 [last                                    ]
end of the file, code   3
```

- The file is 29 bytes: `first line` and a line end (12), `a, b, c` and a line end (9), an
  empty line (2), `last` and a line end (6).
- `FILESIZE(f) =: fsize` gives the size in bytes. `fsize` is an `INTEGER4`.
- `INPUT(...) =: n` gives the number of characters read. It does not count the line end.
  The empty line gives 0.
- The comma in `a, b, c` did not end the field. The manual says that a field read by `INPUT`
  ends at a comma or at a carriage return (RM 9.2). With the format `A40` the whole line came
  back, commas and all. A comma was only tried with `A`.
- At the end of the file the next `INPUT` fails with code 3. The handler runs once and the
  loop stops. There is no other way in this chapter to learn that the file has ended.
  (With no handler the routine would end at the `INPUT`, as in the last section.)

## Write, append, read again

<!-- file: ch19/T1904.PLNC -->
```text
MODULE filemodes
INTEGER ARRAY : stack(0:300)
INTEGER : f, n, k
INTEGER4 : zero := 0, fsize
BOOLEAN : failed
BYTES : line(1:40), rec(0:15)
ROUTINE VOID,VOID (INTEGER) : show(a)
  ON ROUTINEERROR DO
    OUTPUT(1,'A','  (error code') ; OUTPUT(1,'I4',ERRCODE) ; OUTPUT(1,'A',')$')
  ENDON
  OPEN(f,'R','T19MODES','DATA')
  0 =: k
  DO WHILE k < a
    k + 1 =: k
    '                                        ' =: line
    INPUT(f,'A40',line) =: n
    OUTPUT(1,'I3',n) ; OUTPUT(1,'A',' [') ; OUTPUT(1,'A',line) ; OUTPUT(1,'A',']$')
  ENDDO
  FILESIZE(f) =: fsize
  OUTPUT(1,'A','size ') ; OUTPUT(1,'I6',fsize) ; OUTPUT(1,'A','$')
  CLOSE(f)
ENDROUTINE
PROGRAM : main
  INISTACK stack
  ON ROUTINEERROR DO
    TRUE =: failed
  ENDON
  FALSE =: failed
  OPEN(f,'W','T19MODES','DATA')
  IF failed THEN
    FALSE =: failed
    MONITOR_CALL('CreateFile', 'T19MODES:DATA', zero, zero)
    OPEN(f,'W','T19MODES','DATA')
  ENDIF
  OUTPUT(f,'A','one$')
  OUTPUT(f,'A','two$')
  CLOSE(f)
  OUTPUT(1,'A','after W:$')
  show(3)
  OPEN(f,'WA','T19MODES','DATA')
  OUTPUT(f,'A','three$')
  CLOSE(f)
  OUTPUT(1,'A','after WA:$')
  show(4)
  OPEN(f,'W','T19MODES','DATA')
  OUTPUT(f,'A','new$')
  CLOSE(f)
  OUTPUT(1,'A','after W again:$')
  show(2)
ENDROUTINE
ENDMODULE
```

<!-- file: ch19/T1904.diag -->
```text
     52 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch19/T1904.out -->
```text
after W:
  3 [one                                     ]
  3 [two                                     ]
  (error code   3)
  3 [                                        ]
size     10
after WA:
  3 [one                                     ]
  3 [two                                     ]
  5 [three                                   ]
  (error code   3)
  3 [                                        ]
size     17
after W again:
  3 [new                                     ]
  (error code   3)
  3 [                                        ]
size      5
```

- `'W'` throws away what was in the file. After the third open the file holds one line,
  `new`: the size is 5. (Whether the old text goes at the open or at the `CLOSE` was not
  looked at here.)
- `'WA'` adds to the end. After it the file is `one`, `two`, `three`: 10 + 7 = 17 bytes.
- In `show`, the reads that went past the end have the code 3 in the handler, and the number
  that `INPUT` gave back shows **3** for them, not 0. After a failed `INPUT` that number
  holds the code. Do not use it as a count.

## Records at random places

<!-- file: ch19/T1905.PLNC -->
```text
MODULE filerandom
INTEGER ARRAY : stack(0:300)
INTEGER : f, n, k
INTEGER4 : zero := 0, one := 1, fsize
BOOLEAN : failed
BYTES : rec(0:15)
PROGRAM : main
  INISTACK stack
  ON ROUTINEERROR DO
    TRUE =: failed
  ENDON
  FALSE =: failed
  OPEN(f,'WX','T19RAND','DATA')         % WX: random read and write
  IF failed THEN
    FALSE =: failed
    MONITOR_CALL('CreateFile', 'T19RAND:DATA', zero, one)    % one page
    OPEN(f,'WX','T19RAND','DATA')
  ENDIF
  'record number 2 ' =: rec
  OUTPUT(f,2,rec) =: n                  % record 2 first
  OUTPUT(1,'A','wrote') ; OUTPUT(1,'I4',n) ; OUTPUT(1,'A','$')
  'record number 0 ' =: rec
  OUTPUT(f,0,rec) =: n
  OUTPUT(1,'A','wrote') ; OUTPUT(1,'I4',n) ; OUTPUT(1,'A','$')
  FILESIZE(f) =: fsize
  OUTPUT(1,'A','size ') ; OUTPUT(1,'I6',fsize) ; OUTPUT(1,'A','$')
  CLOSE(f)
  OPEN(f,'RX','T19RAND','DATA')
  FOR k IN 0:2 DO
    '................' =: rec
    INPUT(f,k,rec) =: n
    OUTPUT(1,'A','record') ; OUTPUT(1,'I2',k) ; OUTPUT(1,'I4',n) ; OUTPUT(1,'A',' bytes$')
    IF k >< 1 THEN                      % record 1 was never written: show no text
      OUTPUT(1,'A','  [') ; OUTPUT(1,'A',rec) ; OUTPUT(1,'A',']$')
    ENDIF
  ENDFOR
  CLOSE(f)
  OPEN(f,'RX','T19RAND','DATA')
  64 BLOCKSIZE(f)                       % a record is now 64 bytes
  OUTPUT(1,'A','with block size 64:$')
  FOR k IN 0:1 DO
    '................' =: rec
    INPUT(f,k*16,rec) =: n              % record k*16 starts at byte k*1024
    OUTPUT(1,'A','record') ; OUTPUT(1,'I3',k*16) ; OUTPUT(1,'A',' [')
    OUTPUT(1,'A',rec) ; OUTPUT(1,'A',']$')
  ENDFOR
  CLOSE(f)
ENDROUTINE
ENDMODULE
```

<!-- file: ch19/T1905.diag -->
```text
     50 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch19/T1905.out -->
```text
wrote  16
wrote  16
size   1040
record 0  16 bytes
  [record number 0 ]
record 1  16 bytes
record 2  16 bytes
  [record number 2 ]
with block size 64:
record  0 [record number 0 ]
record 16 [record number 2 ]
```

- The access codes `'WX'` (random read and write) and `'RX'` (random read) were run. The
  program makes the file with one page.
- `OUTPUT(f, 2, rec)` writes the BYTES array `rec`, all 16 bytes, as record number 2.
  `INPUT(f, k, rec)` reads record `k`. The first record is number 0. The out-value is
  the number of bytes moved, 16, the size of the array.
- A record is **512 bytes** to start with: record 2 starts at byte 1024. Record 1 was never
  written; reading it still gave 16 bytes. Its text is not printed, because it is not text
  that the program wrote.
- `64 BLOCKSIZE(f)` sets the record size, in bytes. After it, record 16 is at byte 1024 (16
  times 64) and gives the text that was written as record 2 before.
- The size at the top, `size 1040`, is from SINTRAN III: the 1024 bytes in front of record
  2 and its 16. On nd500x the same call gave **2048**, one whole page. This is the first
  place where the two runs do not agree (`BUGS.md` B10). The `.out` is the SINTRAN III one.

## The same with monitor calls

<!-- file: ch19/T1906.PLNC -->
```text
MODULE filemon
INTEGER ARRAY : stack(0:300)
INTEGER : dev, ch, k
INTEGER4 : zero := 0, nbytes
BOOLEAN : failed, done
PROGRAM : main
  INISTACK stack
  ON ROUTINEERROR DO
    TRUE =: failed
  ENDON
  FALSE =: failed
  0 =: dev
  MONITOR_CALL('OpenFile', dev, 0, 'T19MON', 'DATA')
  IF failed THEN
    FALSE =: failed
    MONITOR_CALL('CreateFile', 'T19MON:DATA', zero, zero)
    MONITOR_CALL('OpenFile', dev, 0, 'T19MON', 'DATA')
  ENDIF
  FOR k IN 65:70 DO
    MONITOR_CALL('OutByte', dev, k)
  ENDFOR
  MONITOR_CALL('OutByte', dev, 15B)
  MONITOR_CALL('OutByte', dev, 12B)
  MONITOR_CALL('CloseFile', dev)
  0 =: dev
  MONITOR_CALL('OpenFile', dev, 1, 'T19MON', 'DATA')
  MONITOR_CALL('GetBytesInFile', dev, nbytes)
  OUTPUT(1,'A','bytes in the file') ; OUTPUT(1,'I4',nbytes) ; OUTPUT(1,'A','$')
  FALSE =: done
  ON ROUTINEERROR DO
    OUTPUT(1,'A','  (error code') ; OUTPUT(1,'I4',ERRCODE) ; OUTPUT(1,'A',')$')
    TRUE =: done
  ENDON
  DO WHILE NOT done
    -1 =: ch
    MONITOR_CALL('InByte', dev, ch)
    IF NOT done THEN OUTPUT(1,'I4',ch) ENDIF
  ENDDO
  MONITOR_CALL('CloseFile', dev)
ENDROUTINE
ENDMODULE
```

<!-- file: ch19/T1906.diag -->
```text
     42 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch19/T1906.out -->
```text
bytes in the file   8
  65  66  67  68  69  70  13  10  (error code   3)
```

- `OpenFile` gives the file number back in its first parameter, then the access code, the name
  and the type as two texts. Code 0 gave a file that could be written, code 1 a file that could
  be read. The meaning of the other codes was not run.
- `OutByte` and `InByte` move one character, now to and from the file number instead of the
  terminal of chapter 18. The program wrote A to F (65 to 70) and the line end (13 and 10),
  and read the same eight numbers back.
- `GetBytesInFile` (call 62B) gave the size, 8.
- `InByte` at the end of the file fails with code 3, the same as `INPUT`.
- The monitor calls need the Monitor Call Package; `OPEN`, `CLOSE`, `INPUT` and `OUTPUT` need
  nothing extra. The calls are also the only route to `CreateFile` and `DeleteFile` (call 54B;
  both names are in the names file of chapter 18).
  `DeleteFile` was tried on nd500x and answered code 46 for a file that was there, in every
  spelling of the name that was tried. It is not shown here because that answer could not be
  compared with SINTRAN III. Not verified.

## Closing a file that is not open

<!-- file: ch19/T1907.PLNC -->
```text
MODULE closeunopened
INTEGER ARRAY : stack(0:300)
INTEGER : f
PROGRAM : main
  INISTACK stack
  ON ROUTINEERROR DO
    OUTPUT(1,'A','handler: code') ; OUTPUT(1,'I4',ERRCODE) ; OUTPUT(1,'A','$')
  ENDON
  77 =: f
  CLOSE(f)
  OUTPUT(1,'A','after the close$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch19/T1907.diag -->
```text
     14 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch19/T1907.out -->
```text
after the close
```

Under SINTRAN III, `CLOSE(77)` for a number that was never opened gave **no error**: the
handler did not run. On nd500x the same program printed `handler: code  90` (chapter 18
showed code 87 for `CloseFile` of file 5). So a `CLOSE` with a wrong number is not found
by the run time on SINTRAN III. Close what you opened, and nothing else. This is the second
place where the two runs differ (`BUGS.md` B10). The `.out` is the SINTRAN III one.

## On the ND-100

The ND-100 compiler PLANC-100 F takes the same program. `T1901` was run on it, as `T1901F`
(the same source), with the library `MON-CALL-1B-A00` loaded for `CreateFile`:

<!-- file: ch19/T1901F.diag -->
```text
     34 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch19/T1901F.out -->
```text
[first line                              ]
[second line                             ]
number  12345
```

It printed what the ND-500 program printed. That is the only file program run on the ND-100;
the others were not (not verified for them). What differs between the two machines in
general is in chapter 21.

## What could not be checked

- **Access codes not run**: `'RW'`, `'RC'`, `'WC'`, `'D'` and `'DC'` of RM 9.4. The default
  file type (RM says `SYMB`) was not run. A file name with a user, `(USER)NAME`, was not run.
- **What the codes mean.** 46, 68 and 3 are what came back. The manual of the standard error
  codes was not read for this chapter.
- **Deleting and renaming.** See the note in the monitor call section.
- **Reading and writing numbers other than whole numbers and text.** Only `A` and `I`
  were run on files; `F`, `E`, `D` and `L` work the same way on the terminal (chapters 4 and
  17) but were not run on a file.
- **Our own compiler.** For the ND-500 and the host it builds the file routines (`BUGS.md`
  B10). `T1901` to `T1906` compile with `-I tests/tutorial/ch18` (chapter 1) and pass both
  gates, `tutorial_nd500` and `tutorial_host`: what our program prints is what the real one
  printed. `T1905` and `T1907` are built too, but they are on `tests/tutorial/OPEN` and
  `tests/tutorial/HOST-OPEN`: their `.out` is the SINTRAN III text, and nd500x (and our host
  runtime, which prints what nd500x prints) differs in the two places above (`BUGS.md` B10).
  For the ND-100, `planc --target 100` compiles `T1901F` with no message, as F does: `OPEN` and
  `CLOSE` become calls of the library routines `5OPFI` and `5CLFI`, the same code PLANC-100 F
  makes (probes `FO1` and `FO2`).

## What to carry away

1. A file number comes from `OPEN`; 1 is always the terminal.
2. SINTRAN does not make a file for you. `OPEN` for writing a file that is not there fails
   with 46. Make it with `MONITOR_CALL('CreateFile', ...)` and open again.
3. A failed open is an ordinary routine failure: a handler, or the routine ends.
4. End of file is code 3 from `INPUT` or `InByte`.
5. `'W'` empties the file, `'WA'` adds, `'R'` reads, `'WX'` and `'RX'` take records of 512
   bytes unless `BLOCKSIZE` says otherwise.
6. Do not `CLOSE` a number you did not open: SINTRAN III says nothing, nd500x does.
