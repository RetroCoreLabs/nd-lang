#!/usr/bin/env bash
# gen.sh - builds the probes that measure where the real compilers look for an $INCLUDE file
# (docs/measurements/include-lookup-2026-10-20.md; results: RESULTS.txt).
#
#   tests/oracle-include/gen.sh WORKDIR
#
# Writes WORKDIR/src100/S*.PLNC (ND-100 form), WORKDIR/src500/S*.PLNC (ND-500 form),
# WORKDIR/host/* (the include files) and WORKDIR/put.txt (USER/NAME:TYPE=HOSTFILE, blank
# separated). The include files end with $EOF and have CR LF line ends.
#
# ND-100 (real SINTRAN III under nd100x; users ANNA and KARI are on the default pack, NPC is
# the user who compiles):
#   ORACLE_TIMEOUT=15 ORACLE_PUT="$(cat WORKDIR/put.txt)" tools/oracle/run-probes100.sh WORKDIR/src100/S*.PLNC
# ND-500 (nd500x file layer; user GUEST compiles): copy a SINTRAN root, make the users ANNA and
# KARI, and for every entry of put.txt copy the host file to ROOT/USER/NAME.TYPE (NPC is GUEST
# there):
#   SINTRAN_ROOT=ROOT ORACLE_TIMEOUT=40 tools/oracle/run-probes.sh WORKDIR/src500/S*.PLNC
# The sources are named S<id> so that the source (type PLNC on the ND-100, SYMB on the
# ND-500) never has the name of the include.
set -eu
w="${1:?usage: gen.sh WORKDIR}"
mkdir -p "$w/src100" "$w/src500" "$w/host"
put=""
mk() { # id, the $INCLUDE line
  {
    printf 'MODULE m%s\r\nINTEGER ARRAY : stack(0:300)\r\n%s\r\nPROGRAM : main\r\n  INISTACK stack\r\n' "$1" "$2"
    printf "  OUTPUT(1,'I4',cv)\r\nENDROUTINE\r\nENDMODULE\r\n"
  } > "$w/src500/S$1.PLNC"
  { printf '$ND100-EXTENDED ON\r\n'; cat "$w/src500/S$1.PLNC"; } > "$w/src100/S$1.PLNC"
}
add() { # USER NAME:TYPE value
  local id="$1_$2_$3"; id="${id//:/_}"
  printf 'CONSTANT cv = %s\r\n$EOF\r\n' "$3" > "$w/host/$id"
  put="$put $1/$2=$w/host/$id"
}
# a name WITH a user
add ANNA IA1:SYMB 11;                          mk IA1 '$INCLUDE (ANNA)IA1'
add SYSTEM IA2:SYMB 12;                        mk IA2 '$INCLUDE (ANNA)IA2'
add NPC IA3:SYMB 13;                           mk IA3 '$INCLUDE (ANNA)IA3'
add KARI IA4:SYMB 14;                          mk IA4 '$INCLUDE (ANNA)IA4'
add ANNA IA5:SYMB 15; add SYSTEM IA5:SYMB 25;  mk IA5 '$INCLUDE (ANNA)IA5'
add ANNA IA6:SYMB 16; add NPC IA6:SYMB 26;     mk IA6 '$INCLUDE (ANNA)IA6'
# a name WITHOUT a user
add NPC IB1:SYMB 21;                           mk IB1 '$INCLUDE IB1'
add SYSTEM IB2:SYMB 22;                        mk IB2 '$INCLUDE IB2'
add ANNA IB3:SYMB 23;                          mk IB3 '$INCLUDE IB3'
add NPC IB4:SYMB 24; add SYSTEM IB4:SYMB 34;   mk IB4 '$INCLUDE IB4'
# the user written is the user who compiles (ND-100 only: the ND-500 root has no user NPC)
add NPC IB5:SYMB 25; add SYSTEM IB5:SYMB 35;   mk IB5 '$INCLUDE (NPC)IB5'
add SYSTEM IB6:SYMB 26;                        mk IB6 '$INCLUDE (NPC)IB6'
# nothing there, a user that does not exist, the file type, upper and lower case
mk IC1 '$INCLUDE (ANNA)IC1'
mk IC2 '$INCLUDE IC2'
mk IC3 '$INCLUDE (NOUSER)IC3'
add NPC IC4:DEFS 31;                           mk IC4 '$INCLUDE IC4'
add NPC IC5:DEFS 32;                           mk IC5 '$INCLUDE IC5:DEFS'
add NPC IC6:SYMB 33;                           mk IC6 '$INCLUDE ic6'
add NPC IC7:SYMB 34;                           mk IC7 '$INCLUDE IC7:SYMB'
printf '%s\n' "${put# }" > "$w/put.txt"