# LINKER-B01 on a terminal of type 0, lane 2 (2026-12-12)

Lane 2: SINTRAN III VSX/500 L on nd100x with its emulated ND-5000 (no real ND hardware), a private copy of the
lane-2 pack, user SYSTEM on terminal 1, `tools/image/lane2-commands.sh` with `LANE2_MON_LOG=4000` (nd100x logs the
ND-500 monitor calls with their arguments in OUT-DIR/emulator.err). Command file
`tools/image/lane2-commands/LNK0.cmds`. Run by an AI session.

Why: nd500x `--shell` with terminal type 0 loops about 155,000 times a minute in 503B DVINST and 313B IBRISZ on
device 1. Real SINTRAN decides what LINKER-B01 does there.

## 1. What was printed

`GET-TERMINAL-TYPE 1` after the boot: `TERMINAL TYPE:       0`. Then `ND LINKER-B01`:

```
Terminal type 000 is unknown.
Available terminal types are:

  2: Teletype ASR 33                     3: Tandberg TDV 2115                 
  6: DEC VT100 (80 columns)             53: Tandberg TDV 2200/9 ND-NOTIS      
 80: Tandberg TDV 2200/9 ND-NET         83: Tandberg TDV 2200/9 V2 ND-NOTIS   
 90: Tandberg TDV 2200/9S ND-NET        93: Tandberg TDV 2200/9S ND-NOTIS     
100: Tandberg TDV 2200/9S 25 ND-NET    103: Tandberg TDV 2200/9S 25 ND-NOTIS  
106: Nokia ND-Display Terminal 301     110: Tandberg TDV 1200/1 ND-NET        
113: Tandberg TDV 1200/1 ND-NOTIS      121: Wordplex 80/90                    
131: DEC VT220 (Multinational mode)    132: DEC VT220 (National mode)         
134: DEC VT100 (132 columns)           135: ANSI Standard Terminal            

What is your terminal type?  
```

(each table line ends in spaces as shown; the question ends in two spaces and waits on the same line).

| Answer | What followed |
|---|---|
| nothing for 20 s | nothing; the program waits |
| `0` RETURN | `0` echoed, **no line end**, then the whole text again from `Terminal type 000 is unknown.` |
| `999` RETURN | `999`, no line end, `Terminal type 999 is unknown.` and the whole text again |
| `X` RETURN | no echo (the program writes a BEL, 07, for the letter), then `Terminal type 000 is unknown.` and the text again |
| `2` RETURN | `2`, CR LF, an empty line, the banner (`- ND LINKER, Version B01 ...`, `- NDL entered: ...`), then LINKER-B01:INIT |

The end of LINKER:INIT (the file holds `LIST` CR LF and `SET-ADVANCED-MODE` CR LF):

```
NDL: 
NDL: SET-ADVANCED-MODE
NDL(ADV): 
```

and the program waits at `NDL(ADV): ` for the terminal. `EXIT` returns to `@`.

After the answer 2, `GET-TERMINAL-TYPE 1` gave `TERMINAL TYPE:  -24574`, and a second `ND LINKER-B01` in the
same log-in did not ask: it went straight to the banner and the same three INIT lines.

## 2. The monitor calls (emulator.err)

At the start: 143B, 262B, 143B, **13B (1)**, **16B (1, out)** - type 0 here - then 50B (an open, name length 21B,
access 5), 74B, 144B, 336B (12B, 2, 1, 0), 74B, 144B, and the text written with 504B on device 1 (four writes of 256,
256, 256 and 47 bytes).

The question is read like this, every time it is asked:

- 3B SetEcho (1, -1, table) and 4B SetBreak (1, 0, table, 1);
- **1B InByte on device 1**, one call per byte, each one waiting: during the 20 s with nothing typed the log has
  one 1B and nothing after it - no polling, no 503B, no 313B;
- each byte is echoed by the program itself with 504B of 1 byte (a digit as itself; `X` as 07);
- RETURN ends the answer and is not echoed.

After the answer 2: 74B, 144B, 336B, 74B, 144B, 43B, then **17B SetTerminalType (1, 120002B)**, 16B, 504B of
CR LF, 422B, 143B, 1B, 113B, and the banner. 120002B is -24574 in 16 bits, what GET-TERMINAL-TYPE printed.

LINKER-B01:INIT is opened with 50B and read with **503B on file 41B** (not device 1): three 503B calls, the third
the end of the file, then 43B closes it, 71B, `NDL(ADV): ` with 504B, and the reads of the next command are 1B on
device 1, one per byte.

In the whole run (two linker starts) there is no 313B call, and 503B is only ever on file 41B, three times per
start.

## 3. What this says for nd500x --shell

With terminal type 0, real LINKER-B01 asks the question above and waits in 1B on device 1. A loop of 503B and 313B
on device 1 is not something the real program does at this point on lane 2. (Which answer nd500x gives that sends
the linker there is not measured here; the first calls to compare are 13B and 16B of device 1, and the 50B/503B of
the INIT file.)

## 4. Not measured

- What `LIST` does when typed by hand at `NDL(ADV): ` (no prompt came back within 60 s in this run; `EXIT` then
  returned to `@`).
- Which file the first 50B opens (name length 21B), and what 336B (12B, 2, 1, 0) answered.
