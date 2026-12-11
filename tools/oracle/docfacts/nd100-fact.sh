#!/usr/bin/env bash
# nd100-fact.sh - run a script of console commands on the REAL SINTRAN III (ND-100) and
# BRF-LINKER C01 under nd100x, on a COPY of ND-PLANC.IMG, and keep what they printed and
# the files they made.
#
#   nd100-fact.sh FILESDIR STEPS OUTDIR
#
#   FILESDIR  every file there is put into user PLANC of the image copy before the boot:
#             NAME.BRF becomes NAME:BRF, NAME.PROG becomes NAME:PROG (no parity, as is)
#   STEPS     a text file, one step per line: PROMPT, a TAB, COMMAND. The command is typed;
#             the next step starts when the console text ends with PROMPT (waits STEP_TIMEOUT,
#             default 150 seconds). Lines starting with # are comments. The prompt of the
#             SINTRAN executive is @, that of BRF-LINKER is "Brl: " (the blank is kept).
#             Special lines: "!LOGOUT" (no command); "!LOGIN<TAB>USER" (log in as another
#             user, empty password); "!EXPECT<TAB>REGEX" (wait for the text since the last
#             line typed to match); "!IFSEEN<TAB>REGEX|TEXT" (type TEXT if REGEX matches);
#             "!SEND<TAB>TEXT" (type TEXT and go on at once).
#   OUTDIR    receives transcript.txt (every step, with what the machine answered) and
#             files/ (everything user PLANC holds after the run, taken off the pack with
#             ndtool -x)
#
# The image is copied to a work folder and only the copy is booted; the work folder and its
# copy are deleted at the end (KEEP=1 keeps them). nd100x is started by nd-session.sh, which
# records its PIDs and stops exactly those. Environment: ND_IMAGE_DIR (default
# ~/nd-planc-image), ND_WORK_USER (PLANC), NDTOOL, WORKDIR, STEP_TIMEOUT.
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
SES="$HERE/../../image/nd-session.sh"
FILES="$1"; STEPS="$2"; OUT="$3"
U="${ND_WORK_USER:-PLANC}"
NDTOOL="${NDTOOL:-ndtool}"
W="${WORKDIR:-$HOME/npc-docfacts/run.$$}"
mkdir -p "$OUT"
rm -rf "$W"; mkdir -p "$W"
IMGDIR="${ND_IMAGE_DIR:-$HOME/nd-planc-image}"
cp "$IMGDIR/ND-PLANC.IMG" "$W/ND-PLANC.IMG" && cp "$IMGDIR/machine.ini" "$W/machine.ini" || exit 2
for f in "$FILES"/*; do
  b="$(basename "$f")"; n="${b%.*}"; e="${b##*.}"
  "$NDTOOL" --put "$f" "$U/$n:$e" "$W/ND-PLANC.IMG" < /dev/null > "$W/put-$b.log" 2>&1 \
     || { echo "cannot put $b (see $W/put-$b.log)"; exit 2; }
done
ses() { bash "$SES" "$@" < /dev/null; }
login() {
  # login USER: ESCAPE until the system asks, then the name and an empty password
  local n=0
  while [ $n -lt 12 ]; do
    ses keys "$W" '\033'
    ses expect "$W" "ENTER" 5 && break
    n=$((n+1))
  done
  ses keys "$W" "$1"'\r\r'
  ses wait "$W" "@" 40 "OK"
}
bash "$SES" start "$W" 3000 < /dev/null | tail -1
# The MTAD server prints the last boot message some seconds after SINTRAN III RUNNING; typed
# into before it, a log in's @ can be split by it (lane2-lib.sh lane2_boot_login).
ses expect "$W" "MTAD server initiated" 180 || echo "no MTAD server message within 180 s"
ses quiet "$W" 3 60
login "$U" || { echo "login failed"; ses stop "$W"; exit 2; }
# The pack's start-up job starts XMSG, the servers and the ND-500 swapper at every boot;
# nothing may use the ND-500 before it has ended (nd-session.sh startup).
ses startup "$W" 300 || { echo "the start-up job did not end"; ses stop "$W"; exit 2; }
: > "$OUT/transcript.txt"
while IFS=$'\t' read -r prompt cmd; do
  case "$prompt" in ''|'#'*) continue ;; esac
  if [ "$prompt" = "!LOGOUT" ]; then
    ses send "$W" LOGOUT; ses expect "$W" "--EXIT--" 30; sleep 1
    printf '>>> LOGOUT\n' >> "$OUT/transcript.txt"; continue
  fi
  if [ "$prompt" = "!LOGIN" ]; then
    login "$cmd"
    { printf '>>> login %s\n' "$cmd"; ses show "$W" | tr -d '\000\007'; printf '\n'; } >> "$OUT/transcript.txt"
    continue
  fi
  if [ "$prompt" = "!EXPECT" ]; then
    # wait until the text since the last line typed matches the regular expression
    ses expect "$W" "$cmd" 90; rc=$?
    { printf '>>> (expect "%s", rc=%s)\n' "$cmd" "$rc"; ses show "$W" | tr -d '\000\007'; printf '\n'; } >> "$OUT/transcript.txt"
    continue
  fi
  if [ "$prompt" = "!SEND" ]; then
    # type TEXT and do not wait (a program that is started and answers later)
    ses send "$W" "$cmd"; printf '>>> %s   (typed, no wait)\n' "$cmd" >> "$OUT/transcript.txt"
    continue
  fi
  if [ "$prompt" = "!IFSEEN" ]; then
    # IFSEEN<TAB>REGEX|TEXT: if the text since the last line typed matches REGEX, type TEXT
    if ses show "$W" | grep -a -q -E -- "${cmd%%|*}"; then ses send "$W" "${cmd#*|}"; printf '>>> (typed "%s")\n' "${cmd#*|}" >> "$OUT/transcript.txt"; fi
    continue
  fi
  ses send "$W" "$cmd"
  ses wait "$W" "$prompt" "${STEP_TIMEOUT:-150}"; rc=$?
  { printf '>>> %s   (waiting for "%s", rc=%s)\n' "$cmd" "$prompt" "$rc"; ses show "$W" | tr -d '\000\007'; printf '\n'; } >> "$OUT/transcript.txt"
done < "$STEPS"
ses stop "$W" >> "$OUT/transcript.txt"
rm -rf "$OUT/files"; mkdir -p "$OUT/files"
"$NDTOOL" -x -o "$OUT/files" -F "$U/*" "$W/ND-PLANC.IMG" < /dev/null > "$W/extract.log" 2>&1
[ "${KEEP:-0}" = 1 ] || rm -rf "$W"
echo "done: $OUT/transcript.txt"
