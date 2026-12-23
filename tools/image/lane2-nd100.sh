#!/usr/bin/env bash
# lane2-nd100.sh - assemble, link and run ND-100 MAC probes under SINTRAN III on nd100x, with the
# REAL MAC assembler and the REAL BRF-LINKER C01 of the pack, and keep what each program printed.
# This is the ND-100 half of lane 2 (lane2-probes.sh runs ND-500 programs on the emulated ND-5000).
#
#   lane2-nd100.sh OUT-DIR PROBE.MAC...
#
# What it does, in order:
#   1. copies the base pack (ND5000.IMG) to OUT-DIR/ND5000.IMG and writes OUT-DIR/machine.ini,
#      the machine of lane2-probes.sh. The base pack is only read.
#   2. puts every probe on user SYSTEM as NAME:MAC: )9BEG, the text, )9END, )9EOF, )LINE, CR LF
#      line ends, even parity in bit 7 as SINTRAN III keeps text (set here; the file is put as it
#      is). Without the )LINE, FMAC-1408D reads on past the end of the
#      file and stops with "I/O-ERROR NO SUCH PAGE" (measured 2026-11-30); )LINE gives it back
#      its command mode.
#   3. boots, logs in as SYSTEM, and for each probe:
#        FMAC-1408D, which first asks IMAGE-FILE: (its work file; "M5MACIMG:DATA", new on the
#        first probe), then )9ASSM NAME:MAC,,"NAME:BRF", )9TSS
#        BRF-LINKER-C01, PROGRAM-FILE "PNAME", LOAD NAME, EXIT
#        PNAME                                               (the program runs)
#   4. stops the emulator (by its recorded PIDs) and writes OUT-DIR/NAME/: mac.txt, link.txt,
#      run.txt (the console text of each stage), and NAME.BRF and PNAME.PROG taken off the pack.
#
# Environment:
#   ND_BASE_IMAGE  the pack           (default: ~/repos/nd100x/ND5000.IMG)
#   ND100X         the nd100x binary  (default: ~/repos/nd100x/build/bin/nd100x; nd-session.sh)
#   NDTOOL         the ndtool binary  (default: ndtool)
#   RUN_TIMEOUT    seconds a program may run before ESCAPE (default: 60)
#   RUN_ARGS       text typed after the program name when it is started (default: none)
#   RUN_INPUT      lines typed while the program runs, split at |, each after 3 quiet seconds
#   RUN_KEYS       keys typed (no RETURN added; \033 is ESCAPE) after RUN_INPUT, split at |, each
#                  after 3 quiet seconds
#   MAC_ONLY       set (any value): only assemble each probe; status "mac: 0 diagnostics" when MAC gave
#                  none (no link, no run). For checking that probes run elsewhere assembled clean.
#   MAC_CMD        the command that starts MAC (default: FMAC-1408D, the MAC :PROG of the pack;
#                  ND5000.IMG has no dumped "MAC" subsystem: "MAC" answers NO SUCH FILE NAME)
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
[ $# -ge 2 ] || { echo "usage: lane2-nd100.sh OUT-DIR PROBE.MAC..." >&2; exit 2; }
OUT="$1"; shift
ND_BASE_IMAGE="${ND_BASE_IMAGE:-$HOME/repos/nd100x/ND5000.IMG}"
NDTOOL="${NDTOOL:-ndtool}"
RUN_TIMEOUT="${RUN_TIMEOUT:-60}"
MAC_CMD="${MAC_CMD:-FMAC-1408D}"
SES="$HERE/nd-session.sh"
T="$OUT/transcript.txt"

die() { echo "lane2-nd100: $*" >&2; exit 2; }
[ -f "$ND_BASE_IMAGE" ] || die "no base pack: $ND_BASE_IMAGE (set ND_BASE_IMAGE)"
command -v "$NDTOOL" >/dev/null 2>&1 || die "ndtool not found: $NDTOOL"
if [ -f "$OUT/pids" ]; then
    for p in $(cat "$OUT/pids"); do kill -0 "$p" 2>/dev/null && die "a session is running in $OUT (PID $p)"; done
fi
mkdir -p "$OUT" || die "cannot create $OUT"
rm -f "$OUT/ND5000.IMG"
: > "$T"

# ---- 1. pack and machine ---------------------------------------------------------------------
cp "$ND_BASE_IMAGE" "$OUT/ND5000.IMG" || die "cannot copy the base pack"
chmod u+w "$OUT/ND5000.IMG"
cat > "$OUT/machine.ini" <<'EOF'
# The machine of ND5000.ini (nd100x repository) with the SMD pack only, as lane2-probes.sh.
[machine]
cpu = 100

[controller.smd.0]
enabled = yes
disk0 = ND5000.IMG

[boot]
device = smd.0.0

[mfbus]
size      = 8
base_page = 04100B

[mfbus.part.0]
pages   = 4096
nd100   = yes
nd500_p = yes
nd500_d = yes

[controller.octobus.0]
enabled = yes

[nd5000.1]
enabled = yes
station = 070B
EOF

# ---- 2. the probes on user SYSTEM ------------------------------------------------------------
NAMES=()
for src in "$@"; do
    [ -f "$src" ] || die "no such probe: $src"
    name="$(basename "$src" .MAC)"
    mkdir -p "$OUT/$name"
    { echo ')9BEG'; tr -d '\r' < "$src"; echo ')9END'; echo ')9EOF'; echo ')LINE'; } | sed 's/$/\r/' | tr -d '\200-\377' \
        | python3 -c 'import sys; sys.stdout.buffer.write(bytes(c | ((bin(c).count("1") & 1) << 7) for c in sys.stdin.buffer.read()))' \
        > "$OUT/$name/$name.MAC" || die "python3 could not set the parity of $name"
    "$NDTOOL" --put "$OUT/$name/$name.MAC" "SYSTEM/$name:MAC" "$OUT/ND5000.IMG" < /dev/null > "$OUT/put.log" 2>&1 \
        || die "ndtool could not put $name:MAC: $(tail -1 "$OUT/put.log")"
    NAMES+=("$name")
done

ses() { bash "$SES" "$@" < /dev/null; }
keep() { ses show "$OUT" >> "$T"; printf '\n' >> "$T"; }

# ---- 3. boot, log in, assemble, link, run ----------------------------------------------------
printf '\n==== boot ====\n' >> "$T"
ses start "$OUT" 3600 >> "$T" || die "the emulator did not start"
ses expect "$OUT" "SINTRAN III RUNNING" 180 || { ses all "$OUT" >> "$T"; ses stop "$OUT" >> "$T"; die "no SINTRAN III RUNNING in 180 s (see $T)"; }
ses quiet "$OUT" 3 60
n=0; ok=0
while [ $n -lt 10 ]; do ses keys "$OUT" '\033'; if ses expect "$OUT" "ENTER" 3; then ok=1; break; fi; n=$((n+1)); done
[ $ok -eq 1 ] || { ses stop "$OUT" >> "$T"; die "no ENTER prompt after ESCAPE"; }
ses keys "$OUT" 'SYSTEM\r\r'
ses wait "$OUT" "@" 30 "OK" || { keep; ses stop "$OUT" >> "$T"; die "no log in as SYSTEM"; }
keep

for name in "${NAMES[@]}"; do
    d="$OUT/$name"
    printf '\n==== %s ====\n' "$name" >> "$T"
    : > "$d/mac.txt"
    ses send "$OUT" "$MAC_CMD"; ses quiet "$OUT" 2 30; ses show "$OUT" >> "$d/mac.txt"
    if grep -a -q "IMAGE-FILE" "$d/mac.txt"; then
        if [ -z "${IMG_MADE:-}" ]; then ses send "$OUT" "\"M5MACIMG:DATA\""; IMG_MADE=1; else ses send "$OUT" "M5MACIMG:DATA"; fi
        ses quiet "$OUT" 2 30; ses show "$OUT" >> "$d/mac.txt"
    fi
    ses send "$OUT" ")9ASSM $name:MAC,,\"$name:BRF\""; ses quiet "$OUT" 3 120; ses show "$OUT" >> "$d/mac.txt"
    ses send "$OUT" ")9TSS"
    ses wait "$OUT" "@" 20 || { ses keys "$OUT" '\033'; ses wait "$OUT" "@" 10; }
    ses show "$OUT" >> "$d/mac.txt"; cat "$d/mac.txt" >> "$T"
    grep -a -q "000000 DIAGNOSTICS" "$d/mac.txt" || { echo "mac: diagnostics (see mac.txt)" > "$d/status"; continue; }
    if [ -n "${MAC_ONLY:-}" ]; then echo "mac: 0 diagnostics" > "$d/status"; continue; fi
    : > "$d/link.txt"
    for c in "BRF-LINKER-C01" "PROGRAM-FILE \"P$name\"" "LOAD $name"; do
        ses send "$OUT" "$c"; ses wait "$OUT" "Brl: " 120; ses show "$OUT" >> "$d/link.txt"
    done
    ses send "$OUT" "EXIT"; ses wait "$OUT" "@" 60; ses show "$OUT" >> "$d/link.txt"
    cat "$d/link.txt" >> "$T"
    ses quiet "$OUT" 2 30
    # run.txt is everything from here on: RUN_INPUT and RUN_KEYS move the mark "ses show" reads
    # from, so "show" kept only what came after the last key typed (the MPAY run of 2026-12-14
    # lost its "TIME UNIT:" question that way; tools/image/test/test-lane2-nd100.sh).
    runpos="$(ses pos "$OUT")"
    ses send "$OUT" "P$name${RUN_ARGS:+ $RUN_ARGS}"
    if [ -n "${RUN_INPUT:-}" ]; then
        # lines typed while the program runs, split at |, each after 3 quiet seconds
        IFS='|' read -r -a lines <<< "$RUN_INPUT"
        for l in "${lines[@]}"; do ses quiet "$OUT" 3 30; ses send "$OUT" "$l"; done
    fi
    if [ -n "${RUN_KEYS:-}" ]; then
        # keys typed while the program runs (ses keys: \033 is ESCAPE), split at |, each after 3 quiet
        # seconds, after RUN_INPUT
        IFS='|' read -r -a keys <<< "$RUN_KEYS"
        for k in "${keys[@]}"; do ses quiet "$OUT" 3 30; ses keys "$OUT" "$k"; done
    fi
    if ses wait "$OUT" "@" "$RUN_TIMEOUT"; then
        echo "run: back at @" > "$d/status"
    else
        echo "run: no @ within $RUN_TIMEOUT s, ESCAPE typed" > "$d/status"
        ses keys "$OUT" '\033'; ses wait "$OUT" "@" 20
    fi
    ses from "$OUT" "$runpos" > "$d/run.txt"; cat "$d/run.txt" >> "$T"
done

# ---- 4. stop, take the files off --------------------------------------------------------------
printf '\n==== stop ====\n' >> "$T"
ses send "$OUT" "LOGOUT"; ses expect "$OUT" "--EXIT--" 30; keep
ses stop "$OUT" >> "$T"
rm -rf "$OUT/back"; mkdir -p "$OUT/back"
"$NDTOOL" -x -o "$OUT/back" -F "SYSTEM/*" "$OUT/ND5000.IMG" < /dev/null > "$OUT/back.log" 2>&1
for name in "${NAMES[@]}"; do
    for f in $(find "$OUT/back" -type f \( -iname "$name.BRF*" -o -iname "$name:BRF*" -o -iname "P$name.PROG*" -o -iname "P$name:PROG*" \)); do
        cp "$f" "$OUT/$name/"
    done
    printf '%s: %s\n' "$name" "$(tr '\n' ';' < "$OUT/$name/status" 2>/dev/null)"
done
rm -rf "$OUT/back"
echo "transcript: $T"
