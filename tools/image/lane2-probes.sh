#!/usr/bin/env bash
# lane2-probes.sh - compile, link and run probes with the real PLANC-500 G and ND Linker B01
# under SINTRAN III on the nd100x emulator with its emulated ND-5000 (the machine of
# ~/repos/nd100x/ND5000.ini), and compare every result with lane 1 (the same real binaries
# on the nd500x CPU emulator, oracle-out/NAME and the probe's NAME.out / NAME.diag).
#
#   lane2-probes.sh OUT-DIR PROBE.PLNC...
#
# What it does, in order:
#   1. copies the base pack (ND5000.IMG) to OUT-DIR/ND5000.IMG and writes OUT-DIR/machine.ini:
#      the ND5000.ini machine with the SMD pack only (no floppy, no SCSI, no telnet).
#      The base pack already holds PLANC-500-G00:DOM, LINKER-B01:DOM, PLANC-LIB:NRF and
#      LINKER-AUTO-PLNC:JOB on user SYSTEM (ndtool -t, 2026-10-14); its PLANC-LIB is the one
#      of the lane-1 root, byte for byte (MD5). The base pack is only ever read.
#   2. makes the pack match the lane-1 root (~/npc-oracle-root, user GUEST): puts
#      MON-CALL-LIB-A00:NRF and MON-CALL-NAMES-A:DATA on user SYSTEM (since 2026-11-30 the
#      base pack holds MON-CALL-LIB-A00:NRF, docs/measurements/moncalls-lane2-2026-11-30.md
#      section 5, and ndtool skips a file that is there; it has no MON-CALL-NAMES-A:DATA;
#      the MD5 sums are the ones make-nd-planc-img.sh installs), adds the work user
#      (default LANE2) with GUEST's LINKER-AUTO-PLNC:JOB (SET-ADVANCED-MODE, MON-CALL-LIB-A00
#      and PLANC-LIB as libraries - the linker reads the job file of the user who runs it
#      before the one on SYSTEM, and SYSTEM's loads PLANC-LIB alone), the include files of
#      tests/oracle (NAME.SYMB) and every probe as NAME:PLNC (CR LF line ends, no parity: the
#      way make-nd-planc-img.sh puts sources for PLANC-500).
#   3. boots, logs in as SYSTEM, starts the swapper (ND, START-SWAPPER, EXIT), logs out and
#      logs in as the work user: SYSTEM must start the swapper first after every boot
#      (docs/image/verification.md section 3).
#   4. for each probe: ND PLANC-500-G00, LIST ON, OPTION OBLIST ON,
#      COMPILE NAME:PLNC,"NAME:LIST","NAME:NRF", EXIT - the commands of planc500-oracle.sh;
#      when lane 1 linked the probe (oracle-out/NAME/NAME.DOM is there): ND LINKER-B01,
#      OPEN-DOMAIN "NAME", LOAD NAME, CLOSE, EXIT; then ND NAME.
#   5. stops the emulator (by its recorded PIDs), takes NAME:NRF, NAME:DOM and NAME:LIST off
#      the pack and writes OUT-DIR/NAME/ with: compile.txt, run.txt, output.txt (what the
#      program printed), the files, and one line per probe in OUT-DIR/report.txt.
#
# Probes that read the terminal are not run (their NAME.out was made with ORACLE_INPUT);
# report.txt says "run: not run (input)" for them.
#
# Environment:
#   ND_BASE_IMAGE  the pack                (default: ~/repos/nd100x/ND5000.IMG)
#   ND100X         the nd100x binary       (default: ~/repos/nd100x/build/bin/nd100x)
#   NDTOOL         the ndtool binary       (default: ndtool)
#   NDTOOL_READ    the ndtool that takes the files off the pack (default: NDTOOL). An ndtool
#                  that skips empty sub-index entries puts the segments of a domain 1 MB too
#                  early (fixed in norskdata-ndfs 2026-10-14).
#   ORACLE_OUT     lane-1 results          (default: oracle-out of this repository)
#   ORACLE_ROOT    the lane-1 SINTRAN root (default: ~/npc-oracle-root)
#   ND_WORK_USER   the work user           (default: LANE2)
#   INPUT_PROBES   names that read the terminal, space separated (default: IN01 IN02 IN03 IN04 IN05)
#   LANE2_FILES    more files for the work user, space separated HOSTFILE=NAME:TYPE (a data
#                  file a probe reads); put as they are, no line-end change
#   LANE2_LINK_ALL 1: link and run every probe that compiles, also one lane 1 has not linked

set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
[ $# -ge 2 ] || { echo "usage: lane2-probes.sh OUT-DIR PROBE.PLNC..." >&2; exit 2; }
OUT="$1"; shift
ND_BASE_IMAGE="${ND_BASE_IMAGE:-$HOME/repos/nd100x/ND5000.IMG}"
NDTOOL="${NDTOOL:-ndtool}"
NDTOOL_READ="${NDTOOL_READ:-$NDTOOL}"
ORACLE_OUT="${ORACLE_OUT:-$REPO/oracle-out}"
ORACLE_ROOT="${ORACLE_ROOT:-$HOME/npc-oracle-root}"
U="${ND_WORK_USER:-LANE2}"
INPUT_PROBES="${INPUT_PROBES:-IN01 IN02 IN03 IN04 IN05}"
LANE2_FILES="${LANE2_FILES:-}"
LANE2_LINK_ALL="${LANE2_LINK_ALL:-0}"
SES="$HERE/nd-session.sh"
T="$OUT/transcript.txt"

die() { echo "lane2-probes: $*" >&2; exit 2; }
[ -f "$ND_BASE_IMAGE" ] || die "no base pack: $ND_BASE_IMAGE (set ND_BASE_IMAGE)"
command -v "$NDTOOL" >/dev/null 2>&1 || die "ndtool not found: $NDTOOL"
if [ -f "$OUT/pids" ]; then
    for p in $(cat "$OUT/pids"); do kill -0 "$p" 2>/dev/null && die "a session is running in $OUT (PID $p)"; done
fi
mkdir -p "$OUT" || die "cannot create $OUT"
rm -f "$OUT/ND5000.IMG" "$OUT/report.txt"
: > "$T"

# ---- 1. pack and machine ---------------------------------------------------------------------
cp "$ND_BASE_IMAGE" "$OUT/ND5000.IMG" || die "cannot copy the base pack"
chmod u+w "$OUT/ND5000.IMG"
cat > "$OUT/machine.ini" <<'EOF'
# The machine of ND5000.ini (nd100x repository) with the SMD pack only.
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

# ---- 2. the pack as the lane-1 root has it, and the probes on the work user ------------------
# putfile HOSTFILE USER/NAME:TYPE [MD5]
putfile() {
    if [ -n "${3:-}" ]; then
        [ "$(md5sum "$1" | cut -d' ' -f1)" = "$3" ] || die "$1 is not the expected file (MD5 $3)"
    fi
    "$NDTOOL" --put "$1" "$2" "$OUT/ND5000.IMG" < /dev/null > "$OUT/put.log" 2>&1 \
        || die "ndtool could not put $2: $(tail -1 "$OUT/put.log")"
}
putfile "$ORACLE_ROOT/SYSTEM/MON-CALL-LIB-A00.NRF" "SYSTEM/MON-CALL-LIB-A00:NRF" 4ce5407fe3c0486f3e5e42582c961361
putfile "$ORACLE_ROOT/SYSTEM/MON-CALL-NAMES-A.DATA" "SYSTEM/MON-CALL-NAMES-A:DATA" 2723b9400d0f3bf6e17d669d6c5e5233
"$NDTOOL" --useradd "$U" 6000 "$OUT/ND5000.IMG" < /dev/null > "$OUT/useradd.log" 2>&1 \
    || die "ndtool could not add user $U: $(tail -1 "$OUT/useradd.log")"
[ -f "$ORACLE_ROOT/GUEST/LINKER-AUTO-PLNC.JOB" ] || die "no LINKER-AUTO-PLNC.JOB of user GUEST under $ORACLE_ROOT"
putfile "$ORACLE_ROOT/GUEST/LINKER-AUTO-PLNC.JOB" "$U/LINKER-AUTO-PLNC:JOB"
mkdir -p "$OUT/include"
for inc in "$REPO"/tests/oracle/*/*.SYMB; do
    [ -f "$inc" ] || continue
    b="$(basename "$inc" .SYMB)"
    tr -d '\r' < "$inc" | sed 's/$/\r/' > "$OUT/include/$b.SYMB"
    putfile "$OUT/include/$b.SYMB" "$U/$b:SYMB"
done
for spec in $LANE2_FILES; do
    putfile "${spec%%=*}" "$U/${spec#*=}"
done
NAMES=()
for src in "$@"; do
    [ -f "$src" ] || die "no such probe: $src"
    name="$(basename "$src" .PLNC)"
    mkdir -p "$OUT/$name"
    tr -d '\r' < "$src" | sed 's/$/\r/' > "$OUT/$name/$name.PLNC"
    putfile "$OUT/$name/$name.PLNC" "$U/$name:PLNC"
    NAMES+=("$name")
    echo "$src" > "$OUT/$name/source-path"
done

ses() { bash "$SES" "$@" < /dev/null; }
keep() { ses show "$OUT" >> "$T"; printf '\n' >> "$T"; }
note() { printf '[%s]\n' "$*" >> "$T"; }
# say PROMPT SECONDS LINE: type LINE, wait for PROMPT; the console text goes to the transcript
say() { local rc; ses send "$OUT" "$3"; ses wait "$OUT" "$1" "$2"; rc=$?; keep; [ $rc -eq 0 ] || note "no prompt '$1' within $2 s after: $3"; return $rc; }
seen() { ses show "$OUT" | grep -a -q -E -- "$1"; }

# ---- 3. boot, SYSTEM starts the swapper, the work user logs in -----------------
printf '\n==== boot ====\n' >> "$T"
ses start "$OUT" 14400 >> "$T" || die "the emulator did not start"
ses expect "$OUT" "SINTRAN III RUNNING" 180 || { ses all "$OUT" >> "$T"; ses stop "$OUT" >> "$T"; die "no SINTRAN III RUNNING in 180 s (see $T)"; }
ses quiet "$OUT" 3 60
ses all "$OUT" >> "$T"
n=0; ok=0
while [ $n -lt 10 ]; do ses keys "$OUT" '\033'; if ses expect "$OUT" "ENTER" 3; then ok=1; break; fi; n=$((n+1)); done
[ $ok -eq 1 ] || { ses stop "$OUT" >> "$T"; die "no ENTER prompt after ESCAPE"; }
ses keys "$OUT" 'SYSTEM\r\r'
ses wait "$OUT" "@" 30 "OK" || { keep; ses stop "$OUT" >> "$T"; die "no log in as SYSTEM"; }
keep
say "ND-5000: " 120 "ND" || { ses stop "$OUT" >> "$T"; die "no ND-5000: prompt"; }
say "ND-5000: " 300 "START-SWAPPER" || { ses stop "$OUT" >> "$T"; die "START-SWAPPER did not come back"; }
seen "Allocating memory" || { ses stop "$OUT" >> "$T"; die "the swapper did not start (see $T)"; }
say "@" 60 "EXIT" || { ses stop "$OUT" >> "$T"; die "no @ after the ND-500 monitor"; }
ses send "$OUT" "LOGOUT"; ses expect "$OUT" "--EXIT--" 30; keep; sleep 1
n=0; ok=0
while [ $n -lt 10 ]; do ses keys "$OUT" '\033'; if ses expect "$OUT" "ENTER" 3; then ok=1; break; fi; n=$((n+1)); done
[ $ok -eq 1 ] || { ses stop "$OUT" >> "$T"; die "no ENTER prompt after LOGOUT"; }
ses keys "$OUT" "$U"'\r\r'
ses wait "$OUT" "@" 30 "OK" || { keep; ses stop "$OUT" >> "$T"; die "no log in as $U"; }
keep

# ---- 4. every probe --------------------------------------------------------------------------
LINKER_ASKED=0
for name in "${NAMES[@]}"; do
    d="$OUT/$name"; : > "$d/compile.txt"; rm -f "$d/run.txt" "$d/status"
    printf '\n==== %s ====\n' "$name" >> "$T"
    st="ok"
    ses send "$OUT" "ND PLANC-500-G00"; ses wait "$OUT" "*" 300; keep
    for c in "LIST ON" "OPTION OBLIST ON" "COMPILE $name:PLNC,\"$name:LIST\",\"$name:NRF\""; do
        ses send "$OUT" "$c"
        # The compiler gives its prompt "*" back - or it ends in the middle of a compile and
        # SINTRAN gives "@" (a trap of the compiler; lane 1 shows the same: no summary line
        # in NAME.diag, e.g. DCL05). Both end the wait; the text is kept either way.
        if ! ses expect "$OUT" '^(\*|@)$' 600; then
            st="compile: no prompt"; ses show "$OUT" >> "$d/compile.txt"; keep; break
        fi
        ses quiet "$OUT" 2 30
        ses show "$OUT" >> "$d/compile.txt"
        if [ "$(ses show "$OUT" | tail -1)" = "@" ]; then
            st="compile: the compiler ended without its summary"; keep; break
        fi
        keep
    done
    if [ "$st" = "ok" ]; then
        # EXIT twice, as lane 1 types it (planc500-oracle.sh): a compile that ended inside
        # the module (an open string, LEX12) answers the first EXIT with ILLEGAL MODULE
        # TERMINATION and its prompt "*" again.
        ses send "$OUT" "EXIT"
        if ses expect "$OUT" '^(\*|@)$' 120; then
            ses quiet "$OUT" 2 30
            if [ "$(ses show "$OUT" | tail -1)" = "*" ]; then
                ses show "$OUT" >> "$d/compile.txt"; keep
                ses send "$OUT" "EXIT"
                ses expect "$OUT" '^(\*|@)$' 120; ses quiet "$OUT" 2 30
                if [ "$(ses show "$OUT" | tail -1)" = "*" ]; then
                    # Still in the compiler (LEX12 answers every EXIT so). Lane 1 left
                    # only because nd500x ends a program whose input has run out; under
                    # SINTRAN III it waits at "*". ESCAPE leaves it.
                    ses show "$OUT" >> "$d/compile.txt"; keep
                    ses keys "$OUT" '\033'; ses wait "$OUT" "@" 60
                    st="compile: still in the compiler after two EXITs (left with ESCAPE)"
                fi
            fi
        else
            st="compile: no @ after EXIT"
        fi
        keep
    elif [ "$st" = "compile: no prompt" ]; then
        ses keys "$OUT" '\033'; ses wait "$OUT" "@" 60; keep
    fi
    # A compile with diagnostics is not linked, as on lane 1 (planc500-oracle.sh). PLANC-500
    # writes an NRF even then, and the linked program runs code the compiler had refused:
    # probe MC38 (2026-11-30) had a routine parameter named like a global ("IDENTIFIER
    # ALREADY SPECIFIED/DECLARED") and its 122B calls wrote nothing.
    # The first summary line counts: PLANC-500 G prints it again after EXIT, and that one
    # said 0 DIAGNOSTICS for MC46, which had one (2026-11-30).
    first="$(grep -m1 'LINES COMPILED\.' "$d/compile.txt")"
    if [ "$st" = "ok" ] && ! echo "$first" | grep -q 'COMPILED\. *0 DIAGNOSTICS\.'; then
        nd="$(echo "$first" | grep -o '[0-9]* DIAGNOSTICS\.' | sed 's/ DIAGNOSTICS\.//')"
        st="compile: ${nd:-no summary line} diagnostics"
    fi
    echo "$st" > "$d/status"
    [ "$st" = "ok" ] || continue
    # Linked on lane 1 means its last run says "link: ok" (summary.txt): a NAME.DOM in
    # oracle-out can be left from an older run (EXP05 compiles with an error and has a
    # domain of 2026-10-11).
    if [ "$LANE2_LINK_ALL" != 1 ] && ! grep -q '^link: ok' "$ORACLE_OUT/$name/summary.txt" 2>/dev/null; then
        echo "link: not linked on lane 1" >> "$d/status"; continue
    fi
    ses send "$OUT" "ND LINKER-B01"
    ses expect "$OUT" "What is your terminal type|NDL" 300 || { keep; echo "link: the linker did not start" >> "$d/status"; continue; }
    if seen "What is your terminal type"; then keep; note "typed: 2"; ses send "$OUT" "2"; fi
    ses wait "$OUT" "NDL(ADV): " 120 || { keep; echo "link: no NDL(ADV): prompt" >> "$d/status"; continue; }
    keep
    lst="ok"
    for c in "OPEN-DOMAIN \"$name\"" "LOAD $name" "CLOSE"; do
        note "typed: $c"
        ses send "$OUT" "$c"
        ses wait "$OUT" "NDL(ADV): " 300 || { keep; lst="no NDL(ADV): prompt after $c"; break; }
        ses show "$OUT" >> "$d/link.txt"; keep
    done
    note "typed: EXIT"; ses send "$OUT" "EXIT"; ses wait "$OUT" "@" 120 || lst="no @ after EXIT"; keep
    echo "link: $lst" >> "$d/status"
    [ "$lst" = "ok" ] || continue
    case " $INPUT_PROBES " in *" $name "*) echo "run: not run (input)" >> "$d/status"; continue ;; esac
    # A program that reads the terminal waits there under SINTRAN III; what lane 1 typed
    # for it is not recorded for every probe (GEN28, dcl/ROL01), so it is not run.
    if tr -d ' ' < "$(cat "$d/source-path")" | grep -a -q -i 'INPUT(1,'; then
        echo "run: not run (reads the terminal)" >> "$d/status"; continue
    fi
    ses send "$OUT" "ND $name"
    # The program ends at "@" - also when it traps: SINTRAN prints the trap, "@", and then
    # its ERROR report behind the "@" (BE19), so the wait is for a line "@", then quiet.
    if ses expect "$OUT" '^@$' 300; then
        ses quiet "$OUT" 2 30
        ses show "$OUT" > "$d/run.txt"
        if grep -a -q -E 'PROTECT VIOLATION|Trap number' "$d/run.txt"; then
            echo "run: trapped" >> "$d/status"
        elif grep -a -q -E '^(ERROR|FATAL|INFO) +\* .*PROMAN' "$d/run.txt"; then
            # the ND-5000 monitor's own report ("Nucleus not started", "Error in Nucleus
            # initialisation") came on the console during the run: seen once AFTER the program
            # ended (docs/measurements/moncall-t2-2026-11-30.md batch 5), and it would have gone
            # into output.txt and a golden. The run is refused, not cleaned.
            echo "run: ND-5000 monitor report on the console (PROMAN)" >> "$d/status"
        else
            echo "run: ok" >> "$d/status"
        fi
    else
        ses show "$OUT" > "$d/run.txt"; echo "run: no @ within 300 s" >> "$d/status"
        ses keys "$OUT" '\033'; ses wait "$OUT" "@" 60
    fi
    cat "$d/run.txt" >> "$T"
done

# ---- 5. stop, take the files off, compare ----------------------------------------------------
printf '\n==== stop ====\n' >> "$T"
ses send "$OUT" "LOGOUT"; ses expect "$OUT" "--EXIT--" 30; keep
ses stop "$OUT" >> "$T"

rm -rf "$OUT/back"; mkdir -p "$OUT/back"
"$NDTOOL_READ" -x -o "$OUT/back" -F "$U/*" "$OUT/ND5000.IMG" < /dev/null > "$OUT/back.log" 2>&1
# findback NAME TYPE: the extracted file, whatever case and separator ndtool used
findback() { find "$OUT/back" -type f \( -iname "$1:$2" -o -iname "$1.$2" -o -iname "$1:$2;*" -o -iname "$1.$2;*" \) | head -1; }

for name in "${NAMES[@]}"; do
    d="$OUT/$name"; src="$(cat "$d/source-path")"; pdir="$(dirname "$src")"; o="$ORACLE_OUT/$name"
    line="$name:"
    for ty in NRF DOM LIST; do
        f="$(findback "$name" "$ty")"
        [ -n "$f" ] && cp "$f" "$d/$name.$ty"
    done
    # the compiler's messages, in the form run-probes.sh writes NAME.diag
    tr -d '\r' < "$d/compile.txt" | grep -a -E '^ +[0-9]+( +[(][0-9]+[)])?(/[^ ]+)? +[*][*][*] |LINES COMPILED' \
        | awk '{print} /LINES COMPILED/{exit}' > "$d/diag.txt"
    if [ -f "$pdir/$name.diag" ]; then
        cmp -s "$d/diag.txt" "$pdir/$name.diag" && line="$line diag=same" || line="$line diag=DIFF"
    fi
    if [ -f "$o/$name.NRF" ] && [ -f "$d/$name.NRF" ]; then
        cmp -s "$o/$name.NRF" "$d/$name.NRF" && line="$line NRF=same" || line="$line NRF=DIFF"
    elif [ -f "$o/$name.NRF" ]; then line="$line NRF=MISSING"
    fi
    # a domain differs from lane 1 in two measured ways (LINKLOCK, the linker's segment
    # numbers); dom-diff-kind.py says "known" when nothing else differs
    if [ -f "$o/$name.DOM" ] && [ -f "$d/$name.DOM" ]; then
        line="$line DOM=$(python3 -I "$HERE/dom-diff-kind.py" "$o/$name.DOM" "$d/$name.DOM" | tr ' ' '_')"
    elif grep -q '^link: ok' "$o/summary.txt" 2>/dev/null; then line="$line DOM=MISSING"
    fi
    if [ -f "$d/run.txt" ]; then
        # what the program printed: the lines after the typed "ND NAME", without the last "@"
        tr -d '\r' < "$d/run.txt" | sed '1{/ND /d}' | sed '${/^@$/d}' > "$d/output.txt"
        if [ -f "$pdir/$name.out" ]; then
            cmp -s "$d/output.txt" "$pdir/$name.out" && line="$line out=same" || line="$line out=DIFF"
        fi
    fi
    line="$line [$(tr '\n' ';' < "$d/status")]"
    echo "$line" >> "$OUT/report.txt"
done
cat "$OUT/report.txt"
echo "transcript: $T"
