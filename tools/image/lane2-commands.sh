#!/usr/bin/env bash
# lane2-commands.sh - put files on a private copy of the lane-2 pack, boot SINTRAN III VSX/500 L
# on nd100x with its emulated ND-5000, log in as the work user and type a list of commands,
# each followed by a wait for what SINTRAN or the program prints. For running a real ND program
# (a compiler, a tool) under SINTRAN III to see what it does there, the counterpart of the same
# run under nd500x --monitor.
#
#   lane2-commands.sh OUT-DIR COMMANDS-FILE
#
# COMMANDS-FILE: one command a line, three fields split by a TAB:
#     REGEX<TAB>SECONDS<TAB>TEXT
# TEXT is typed with RETURN, then the run waits up to SECONDS for REGEX (grep -E) in the
# console text since the typing. TEXT may be empty (a bare RETURN). A line "ESC<TAB>SECONDS<TAB>"
# types ESCAPE and waits for "@". Lines starting with # are skipped. A wait that times out is
# noted in the transcript and the run goes on.
#
# The pack: ND_BASE_IMAGE copied to OUT-DIR/ND5000.IMG (the base is only read), the work user
# added (ndtool --useradd), then the files of LANE2_FILES put on it. At the end the work user's
# files are taken off into OUT-DIR/back. The whole console text: OUT-DIR/transcript.txt.
#
# Environment:
#   ND_BASE_IMAGE  the pack            (default: ~/repos/nd100x/ND5000.IMG)
#   NDTOOL         the ndtool binary   (default: ndtool)
#   ND_WORK_USER   the work user       (default: LANE2)
#   LANE2_FILES    files to put, space separated HOSTFILE=USER/NAME:TYPE, put as they are; a file of
#                  type :C with a line that does not end in CR LF stops the run
#   LANE2_MON_LOG  N: nd100x logs the first N ND-500 monitor calls of each CPU with their arguments
#                  (machine.ini [runtime] log = mms:info, MFBUS_MON_LOG=N) in OUT-DIR/emulator.err

set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
[ $# -eq 2 ] || { echo "usage: lane2-commands.sh OUT-DIR COMMANDS-FILE" >&2; exit 2; }
OUT="$1"; CMDS="$2"
ND_BASE_IMAGE="${ND_BASE_IMAGE:-$HOME/repos/nd100x/ND5000.IMG}"
NDTOOL="${NDTOOL:-ndtool}"
U="${ND_WORK_USER:-LANE2}"
LANE2_FILES="${LANE2_FILES:-}"
SES="$HERE/nd-session.sh"
T="$OUT/transcript.txt"
die() { echo "lane2-commands: $*" >&2; exit 2; }
. "$HERE/lane2-lib.sh"

[ -f "$ND_BASE_IMAGE" ] || die "no base pack: $ND_BASE_IMAGE"
[ -f "$CMDS" ] || die "no commands file: $CMDS"
if [ -f "$OUT/pids" ]; then
    for p in $(cat "$OUT/pids"); do kill -0 "$p" 2>/dev/null && die "a session is running in $OUT (PID $p)"; done
fi
mkdir -p "$OUT" || die "cannot create $OUT"
: > "$T"
cp "$ND_BASE_IMAGE" "$OUT/ND5000.IMG" || die "cannot copy the base pack"
chmod u+w "$OUT/ND5000.IMG"
lane2_machine_ini "$OUT"
if [ -n "${LANE2_MON_LOG:-}" ]; then
    printf '\n[runtime]\nlog = mms:info\n' >> "$OUT/machine.ini"
    export MFBUS_MON_LOG="$LANE2_MON_LOG"
fi
# A user the pack has already (SYSTEM, to run a program as SYSTEM) is not added again.
if "$NDTOOL" -u "$OUT/ND5000.IMG" < /dev/null 2>/dev/null | grep -Eq "^ +\[[0-9]+\] +$U( |$)"; then
    : > "$OUT/useradd.log"
else
    "$NDTOOL" --useradd "$U" 6000 "$OUT/ND5000.IMG" < /dev/null > "$OUT/useradd.log" 2>&1 \
        || die "ndtool could not add user $U: $(tail -1 "$OUT/useradd.log")"
fi
for spec in $LANE2_FILES; do
    # NC-A06 takes a C source with bare LF line ends and, when it has a # line, writes an object
    # with no program in it and "code generation : ok" (docs/measurements/stdio-fs-2026-12-01.md
    # section 7). ND's own EXAMPLE:C has CR LF.
    case "${spec#*=}" in
        *:C) grep -q -v "$(printf '\r')\$" "${spec%%=*}" \
                 && die "${spec%%=*}: a C source needs CR LF line ends (a line without CR was found)" ;;
    esac
    "$NDTOOL" --put "${spec%%=*}" "${spec#*=}" "$OUT/ND5000.IMG" < /dev/null > "$OUT/put.log" 2>&1 \
        || die "ndtool could not put ${spec#*=}: $(tail -1 "$OUT/put.log")"
done

lane2_boot_login

TAB="$(printf '\t')"
while IFS="$TAB" read -r rx secs text; do
    case "$rx" in ''|'#'*) continue ;; esac
    if [ "$rx" = "ESC" ]; then
        note "typed: ESCAPE"; ses keys "$OUT" '\033'; ses wait "$OUT" "@" "$secs"; keep; continue
    fi
    note "typed: $text"
    ses send "$OUT" "$text"
    ses expect "$OUT" "$rx" "$secs" || note "no '$rx' within $secs s after: $text"
    ses quiet "$OUT" 2 30
    keep
done < "$CMDS"

printf '\n==== stop ====\n' >> "$T"
ses send "$OUT" "LOGOUT"; ses expect "$OUT" "--EXIT--" 30; keep
ses stop "$OUT" >> "$T"
rm -rf "$OUT/back"; mkdir -p "$OUT/back"
"$NDTOOL" -x -o "$OUT/back" -F "$U/*" "$OUT/ND5000.IMG" < /dev/null > "$OUT/back.log" 2>&1
echo "transcript: $T"
