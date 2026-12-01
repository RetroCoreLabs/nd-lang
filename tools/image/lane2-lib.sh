#!/usr/bin/env bash
# lane2-lib.sh - the parts of a lane-2 run that every lane-2 script shares: the machine
# (SINTRAN III VSX/500 L on nd100x with its emulated ND-5000, SMD pack only), the session
# helpers and the boot (SYSTEM starts the swapper, then the work user logs in).
# Sourced by lane2-probes.sh and lane2-commands.sh. The caller sets OUT (the session
# directory), T (the transcript), SES (nd-session.sh), U (the work user) and die().

# lane2_machine_ini DIR: the ND5000.ini machine with the SMD pack only (no floppy, no SCSI,
# no telnet); the pack is DIR/ND5000.IMG.
lane2_machine_ini() {
    local OUT="$1"
    cat > "$OUT/machine.ini" <<'EOF'
# The machine of ND5000.ini (nd100x repository) with the SMD pack only.
[machine]
# ND-120/CX with 32-bit floating point, as ND5000.ini. The NUCLEUS server NKSERV gives up unless
# GetSystemInfo (MON 262B) gives CPU type 5; PROMAN then prints "Nucleus not started" (1010B:25B)
# and "Error in Nucleus initialisation" (1050B:16B) about 90 s after boot. NDInsight
# SINTRAN/ND5000/DOMINO-NUCLEUS-PROMAN-2026-11-04.md section 6.
cpu = ND120CX
fpp = 32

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
}

ses() { bash "$SES" "$@" < /dev/null; }
keep() { ses show "$OUT" >> "$T"; printf '\n' >> "$T"; }
note() { printf '[%s]\n' "$*" >> "$T"; }
# say PROMPT SECONDS LINE: type LINE, wait for PROMPT; the console text goes to the transcript
say() { local rc; ses send "$OUT" "$3"; ses wait "$OUT" "$1" "$2"; rc=$?; keep; [ $rc -eq 0 ] || note "no prompt '$1' within $2 s after: $3"; return $rc; }
seen() { ses show "$OUT" | grep -a -q -E -- "$1"; }

# lane2_boot_login: boot, log in as SYSTEM, start the swapper (ND, START-SWAPPER, EXIT),
# log out and log in as the work user $U. SYSTEM must start the swapper first after every
# boot (docs/image/verification.md section 3).
lane2_boot_login() {
    printf '\n==== boot ====\n' >> "$T"
    ses start "$OUT" 14400 >> "$T" || die "the emulator did not start"
    ses expect "$OUT" "SINTRAN III RUNNING" 180 || { ses all "$OUT" >> "$T"; ses stop "$OUT" >> "$T"; die "no SINTRAN III RUNNING in 180 s (see $T)"; }
    # The MTAD server prints the last boot message of this pack some seconds after SINTRAN III
    # RUNNING. On a busy host it came after the log in's @, so the wait for a screen ending in @
    # failed (no log in as SYSTEM, 2026-12-01). Wait for it; a pack without it goes on after 60 s.
    ses expect "$OUT" "MTAD server initiated" 60 || note "no MTAD server message within 60 s"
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
}
