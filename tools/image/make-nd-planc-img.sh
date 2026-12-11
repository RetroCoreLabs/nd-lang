#!/usr/bin/env bash
# make-nd-planc-img.sh - build ND-PLANC.IMG: one SINTRAN III pack with the real PLANC tool
# chains for the ND-100 and the ND-500, their libraries, and a user to work in.
#
#   make-nd-planc-img.sh [OUT-DIR]          OUT-DIR defaults to ~/nd-planc-image
#
# What it does, in order:
#   1. checks the tools and every source; a source it cannot find is named with the variable
#      that points at it. A needed source that is missing stops the build; an optional one
#      (the PLANC-100 I01 files) is reported and left out.
#   2. copies the base pack to OUT-DIR/ND-PLANC.IMG. The base and every other source is only
#      ever read.
#   3. collects every file to install in OUT-DIR/stage and checks its MD5 sum against the
#      sum written in this script. A file with another sum is not installed: the build stops.
#   4. adds the work user, moves the ND-500 domains PLANC-500-G00:DOM and LINKER-B01:DOM from
#      user SYSTEM to user DOMAIN-USER (the place the install notes give them), and puts every
#      file on the pack with ndtool.
#   5. takes every installed file off the pack again and compares it with what was put.
#   6. writes OUT-DIR/manifest.txt (every file, its size, its sum, where it came from) and
#      OUT-DIR/machine.ini (the machine nd100x needs for this pack).
#   7. boots the pack under nd100x, logs in as SYSTEM, waits until the base's start-up job has
#      ended (it starts XMSG, the servers and the ND-500 swapper at every boot; nobody types
#      START-SWAPPER), and defines the standard domains
#      PLANC-500 and LINKER in the ND-500 monitor and reads the monitor's list back. With the
#      I01 files it installs PLANC-100-I01, one program on two reentrant segments (A and B), with
#      DUMP-PROGRAM-REENTRANT and LOAD-REENTRANT-SEGMENT as in lane2-planc100-i.sh, and reads
#      LIST-REENTRANT back. Then it logs out and stops the emulator (by the PIDs it recorded).
#
# Step 7 is the only one that needs SINTRAN itself. That was measured, not assumed
# (docs/image/verification.md): a new-format :DOM file runs from the pack as soon as the file
# is there, the pack's swap file is already defined, and programs and libraries on user SYSTEM
# are found from another user by their bare names. A domain on DOMAIN-USER is NOT found by its
# bare name (ND PLANC-500-G00 as user PLANC: NO SUCH DOMAIN, measured 2026-12-11); it is found as
# (DOMAIN-USER)PLANC-500-G00 or by the standard domain name step 7 defines. verify-nd-planc-img.sh boots a copy of the
# result and runs both tool chains on it.
#
# Environment - every default is under ~ or beside this script:
#   ND_BASE_IMAGE       the pack the image starts from: SINTRAN III with ND-500 support,
#                       PLANC-500, the ND Linker and the BRF linker.
#                                           (default: ~/repos/nd100x/ND5000.IMG)
#   ND100_SOURCE_IMAGE  a pack that holds PLANC-100 F, its libraries, the Monitor Call
#                       Package and the ND-100 screen libraries on user SYSTEM.
#                                           (default: ~/repos/nd100x/BIGDISK0-K-100.IMG)
#   ND500_ROOT          the SINTRAN root of the standalone nd500x emulator; SYSTEM/ under it
#                       holds the linker job files, PLANC-LIB-F00 and COBOL-85-LIB.
#                                           (default: ~/ND500USERS)
#   ND_ARCHIVE          the norskdata-software-archive repository (floppy images by MD5 sum);
#                       the PLANC-SCREEN-H floppy with INTERF:NRF is taken from it.
#                                           (default: ~/repos/norskdata-software-archive)
#   NDINSIGHT           the NDInsight repository; the XMSG library for PLANC (ND-10609) is
#                       taken from Installation/Software/ND-10609/files in it. If it is not
#                       set or not there, the same files are taken from ND100_SOURCE_IMAGE
#                       (same MD5 sums, checked).         (default: ~/repos/NDInsight)
#   PLANC_I01_DIR       a directory with the loose PLANC-100 I01 files (PLANC-100-A-I01:PROG,
#                       PLANC-100-B-I01:PROG, PLANC-1BANK-I01:BRF, PLANC-2BANK-I01:BRF,
#                       PLANC-I:HELP; names with ":" or with "." and in any letter case).
#                       Optional.                         (default: not set)
#   NEW_PLANC           this repository (for tests/corpus/include).
#                                           (default: two directories above this script)
#   ND_WORK_USER        the SINTRAN user made for our work     (default: PLANC)
#   ND_WORK_QUOTA       its pages                              (default: 3000)
#   NDTOOL              the ndtool binary                      (default: ndtool, on PATH)
#   ND100X              the nd100x binary, for step 7  (default: ~/repos/nd100x/build/bin/nd100x)
#
# Exit status: 0 = image built and checked; 2 = a tool or a needed source is missing or a
# file is not the expected one; 3 = a file did not come back from the pack as it was put;
# 4 = the files are on the pack but step 7 did not work (the message says where it stopped).

set -u

HERE="$(cd "$(dirname "$0")" && pwd)"
OUT="${1:-${ND_IMAGE_DIR:-$HOME/nd-planc-image}}"
ND_BASE_IMAGE="${ND_BASE_IMAGE:-$HOME/repos/nd100x/ND5000.IMG}"
ND100_SOURCE_IMAGE="${ND100_SOURCE_IMAGE:-$HOME/repos/nd100x/BIGDISK0-K-100.IMG}"
ND500_ROOT="${ND500_ROOT:-$HOME/ND500USERS}"
ND_ARCHIVE="${ND_ARCHIVE:-$HOME/repos/norskdata-software-archive}"
NDINSIGHT="${NDINSIGHT:-$HOME/repos/NDInsight}"
PLANC_I01_DIR="${PLANC_I01_DIR:-}"
NEW_PLANC="${NEW_PLANC:-$(cd "$HERE/../.." && pwd)}"
ND_WORK_USER="${ND_WORK_USER:-PLANC}"
ND_WORK_QUOTA="${ND_WORK_QUOTA:-3000}"
NDTOOL="${NDTOOL:-ndtool}"

# The PLANC-SCREEN-H floppy in the archive: images/<md5 of the image>/<name>.img.gz
SCREEN_FLOPPY="$ND_ARCHIVE/images/3a0a2e81d2753bfc3e191bf459275b2b/8_nd_f17b_planc-screen-h.img.gz"

IMG="$OUT/ND-PLANC.IMG"
STAGE="$OUT/stage"
MANIFEST="$OUT/manifest.txt"

say() { echo "make-nd-planc-img: $*"; }
die() { echo "make-nd-planc-img: $*" >&2; exit 2; }
md5of() { md5sum "$1" | cut -d' ' -f1; }

# ---- 1. tools and sources ----------------------------------------------------------------
command -v python3 >/dev/null 2>&1 || die "python3 not found"
command -v "$NDTOOL" >/dev/null 2>&1 || die "ndtool not found: $NDTOOL (set NDTOOL)"
[ -f "$ND_BASE_IMAGE" ] || die "the base pack is not there: $ND_BASE_IMAGE (set ND_BASE_IMAGE)"
[ -f "$ND100_SOURCE_IMAGE" ] || die "the pack with PLANC-100 is not there: $ND100_SOURCE_IMAGE (set ND100_SOURCE_IMAGE)"
[ -d "$ND500_ROOT/SYSTEM" ] || die "no SYSTEM directory under the ND-500 root: $ND500_ROOT (set ND500_ROOT)"
[ -f "$SCREEN_FLOPPY" ] || die "the PLANC-SCREEN-H floppy is not in the archive: $SCREEN_FLOPPY (set ND_ARCHIVE)"
[ -d "$NEW_PLANC/tests/corpus/include" ] || die "no tests/corpus/include under $NEW_PLANC (set NEW_PLANC)"
XMSG_DIR="$NDINSIGHT/Installation/Software/ND-10609/files"
if [ -d "$XMSG_DIR" ]; then
    XMSG_FROM="the NDInsight repository, Installation/Software/ND-10609/files"
else
    say "the NDInsight repository is not at $NDINSIGHT (set NDINSIGHT):"
    say "  the XMSG library files are taken from the ND-100 source pack instead (same MD5 sums)"
    XMSG_DIR=""
    XMSG_FROM="user SYSTEM of the ND-100 source pack (the NDInsight repository was not given)"
fi
HAVE_I01=0
if [ -z "$PLANC_I01_DIR" ]; then
    say "PLANC_I01_DIR is not set: PLANC-100 I01 is left out (version F is installed)"
elif [ ! -d "$PLANC_I01_DIR" ]; then
    say "PLANC_I01_DIR is not a directory: $PLANC_I01_DIR - PLANC-100 I01 is left out"
else
    HAVE_I01=1
fi
if [ -f "$OUT/pids" ]; then
    for p in $(cat "$OUT/pids"); do
        kill -0 "$p" 2>/dev/null && die "an emulator session is running in $OUT (PID $p); stop it first: nd-session.sh stop $OUT"
    done
fi

mkdir -p "$OUT" || die "cannot create $OUT"
rm -rf "$STAGE"; mkdir -p "$STAGE/src100" "$STAGE/floppy" "$STAGE/put" "$STAGE/back"
: > "$MANIFEST"

# ---- 2. the base pack, copied ------------------------------------------------------------
say "copying the base pack to $IMG"
cp "$ND_BASE_IMAGE" "$IMG" || die "cannot copy the base pack"
chmod u+w "$IMG"

# ---- 3. collect the files ----------------------------------------------------------------
# The ND-100 source pack is read with ndtool -x (extract); it is never written.
"$NDTOOL" -x -o "$STAGE/src100" -F 'SYSTEM/*' "$ND100_SOURCE_IMAGE" < /dev/null > "$STAGE/src100.log" 2>&1 \
    || die "cannot read user SYSTEM of $ND100_SOURCE_IMAGE (see $STAGE/src100.log)"
gzip -dc "$SCREEN_FLOPPY" > "$STAGE/floppy/planc-screen-h.img" || die "cannot unpack $SCREEN_FLOPPY"
"$NDTOOL" -x -o "$STAGE/floppy" "$STAGE/floppy/planc-screen-h.img" < /dev/null > "$STAGE/floppy.log" 2>&1 \
    || die "cannot read the PLANC-SCREEN-H floppy (see $STAGE/floppy.log)"

# find_i01 NAME TYPE: the loose file, written NAME:TYPE or NAME.TYPE, in any letter case
find_i01() {
    find "$PLANC_I01_DIR" -maxdepth 1 -type f \( -iname "$1:$2" -o -iname "$1.$2" \) 2>/dev/null | head -1
}

NFILES=0
FAILED=0
# install SINTRAN-NAME USER HOSTFILE MD5 PARITY SOURCE-TEXT
#   PARITY: "raw" = bytes as they are; "text" = even parity is set in bit 7 of every byte first (even),
#   which is how SINTRAN keeps text. The bytes of STAGE/put are always put as they are.
even() { python3 -c 'import sys
d = open(sys.argv[1], "rb").read()
open(sys.argv[2], "wb").write(bytes(b & 127 | (bin(b & 127).count("1") & 1) << 7 for b in d))' "$1" "$2"; }
install() {
    local name="$1" user="$2" file="$3" want="$4" parity="$5" from="$6" got tmp
    [ -f "$file" ] || die "source file missing for $name: $file ($from)"
    got="$(md5of "$file")"
    [ "$got" = "$want" ] || die "$name: $file is not the expected file (MD5 $got, expected $want; source: $from)"
    tmp="$STAGE/put/$user.${name/:/.}"
    if [ "$parity" = "text" ]; then
        even "$file" "$tmp" || die "python3 could not set the parity of $name"
    else
        cp "$file" "$tmp" || die "cannot copy $file"
    fi
    "$NDTOOL" --put "$tmp" "$user/$name" "$IMG" < /dev/null > "$STAGE/put.log" 2>&1 \
        || die "ndtool could not put $name on the pack: $(tail -1 "$STAGE/put.log")"
    printf '%s\t%s\t%s\t%s\t%s\t%s\n' "$name" "$user" "$(stat -c %s "$file")" "$got" "$parity" "$from" >> "$MANIFEST"
    NFILES=$((NFILES+1))
}
# present SINTRAN-NAME USER MD5 SOURCE-TEXT: a file the base pack already holds; checked in step 5
present() {
    printf '%s\t%s\t%s\t%s\t%s\t%s\n' "$1" "$2" "-" "$3" "base" "$4" >> "$MANIFEST"
    NFILES=$((NFILES+1))
}

say "adding user $ND_WORK_USER ($ND_WORK_QUOTA pages)"
"$NDTOOL" --useradd "$ND_WORK_USER" "$ND_WORK_QUOTA" "$IMG" < /dev/null > "$STAGE/useradd.log" 2>&1 \
    || die "cannot add user $ND_WORK_USER (see $STAGE/useradd.log)"

BASE="the base pack (the nd100x repository's ND5000.IMG)"
S100="user SYSTEM of the nd100x repository's BIGDISK0-K-100.IMG"
R500="SYSTEM in the standalone nd500x root (~/ND500USERS)"
FLOP="the PLANC-SCREEN-H floppy in the norskdata-software-archive repository"
CORP="tests/corpus/include of this repository (repaired line ends)"
I01="the loose PLANC-100 I01 files (PLANC_I01_DIR)"
S="$STAGE/src100"; R="$ND500_ROOT/SYSTEM"

# -- already on the base pack ---------------------------------------------------------------
present LINKER-B01:HELP       SYSTEM c171183fdc2fbcda16a88a0f75493fa1 "$BASE"
present LINKER-B01:INIT       SYSTEM 3d2c4df1a56f9af52286ff5aecdd457d "$BASE"
present LINKER-AUTO:JOB       SYSTEM ca19455641a14e32686fffc77865d78d "$BASE"
present LINKER-AUTO-PLNC:JOB  SYSTEM 7dbaa121c0e85c451c024327b4db7795 "$BASE"
present LINKER-AUTO-C:JOB     SYSTEM c90b68982a58fb62495699a91a76abd9 "$BASE"
present LINKER-AUTO-FORT:JOB  SYSTEM c90b68982a58fb62495699a91a76abd9 "$BASE"
present PLANC-LIB:NRF         SYSTEM df9daeb9733969b6a388f08a6e872b80 "$BASE"
present BRF-LINKER-C01:PROG   SYSTEM d21a1e8592dcd4ecfe0d6cc0fe8ec420 "$BASE"
present DDBTABLES-C11:VTM     SYSTEM 12b4da75896d027466989627e1cb9a60 "$BASE"
present DDBTABLES-D11:VTM     SYSTEM 12b4da75896d027466989627e1cb9a60 "$BASE"
present DDBTABLES-E11:VTM     SYSTEM 67bd2e8c6401ab1b538803e752b3b324 "$BASE"
present DDBTABLES-G06:VTM     SYSTEM 6c147537db056cae6594e72c5a331807 "$BASE"

# -- ND-500 programs: moved from SYSTEM to DOMAIN-USER ---------------------------------------
# The install notes put ND-500 domains on user DOMAIN-USER (NDInsight
# Installation/ND500-PROGRAM-INSTALL-LINKAGE-LOADER-210319.md: "the installer's own convention
# is DOMAIN-USER"); the base pack already has that user (2000 pages, SYSTEM a friend with RWACD)
# and keeps CONVERT-DOM-A03:DOM there with its :HELP and :INIT on SYSTEM. So only the :DOM files
# move; LINKER-B01:HELP and :INIT stay on SYSTEM. DOMAIN-USER's own default file access gives the
# public nothing, so each file gets the access the SYSTEM copy had: public R, friend RWA,
# own RWAD. Other users reach them through the standard domains of step 7 (PLANC-500, LINKER)
# or as (DOMAIN-USER)NAME; a bare file name is looked up on the user and on SYSTEM only.
move_dom() {  # move_dom NAME:DOM MD5
    local name="$1" want="$2" f="$STAGE/put/DOMAIN-USER.${1/:/.}"
    "$NDTOOL" -x -o "$STAGE/put" -F "SYSTEM/$name" "$IMG" < /dev/null > "$STAGE/move.log" 2>&1
    [ -f "$STAGE/put/${name/:/.}" ] || die "the base pack has no (SYSTEM)$name"
    mv "$STAGE/put/${name/:/.}" "$f"
    [ "$(md5of "$f")" = "$want" ] || die "(SYSTEM)$name on the base is not the expected file (MD5 $(md5of "$f"), expected $want)"
    # The SYSTEM copy goes first: with a file of the same name on SYSTEM, ndtool 0.0.9
    # --set-file-access DOMAIN-USER/NAME changes (SYSTEM)NAME instead (measured 2026-12-11).
    # The access is read back below either way.
    "$NDTOOL" -f --rm "SYSTEM/$name" "$IMG" < /dev/null > "$STAGE/move.log" 2>&1 \
        || die "ndtool could not delete (SYSTEM)$name"
    "$NDTOOL" --put "$f" "DOMAIN-USER/$name" "$IMG" < /dev/null >> "$STAGE/move.log" 2>&1 \
        || die "ndtool could not put $name on DOMAIN-USER: $(tail -1 "$STAGE/move.log")"
    "$NDTOOL" --set-file-access R,RWA,RWAD "DOMAIN-USER/$name" "$IMG" < /dev/null >> "$STAGE/move.log" 2>&1 \
        || die "ndtool could not set the access of (DOMAIN-USER)$name"
    "$NDTOOL" --stat "DOMAIN-USER/$name" "$IMG" < /dev/null 2>&1 | grep -a -q -E '^AccessBits PUBLIC +: READ$' \
        || die "(DOMAIN-USER)$name does not have public read access after --set-file-access"
    printf '%s\t%s\t%s\t%s\t%s\t%s\n' "$name" DOMAIN-USER "$(stat -c %s "$f")" "$want" raw "$BASE, moved from SYSTEM" >> "$MANIFEST"
    NFILES=$((NFILES+1))
}
say "moving the ND-500 domains to DOMAIN-USER"
move_dom PLANC-500-G00:DOM b55b3134315b6a85a0ce6215c723bc0b
move_dom LINKER-B01:DOM    a01e3fd3d307add8b4789e61c2c55e1a

# -- ND-100: compiler, runtime libraries, Monitor Call Package, screen libraries ------------
install PLANC-100-F00:PROG    SYSTEM "$S/PLANC-100-F00.PROG"    4794f7248f1e2f28c580ec5155dc0d91 raw "$S100"
install PLANC-1BANK-F00:BRF   SYSTEM "$S/PLANC-1BANK-F00.BRF"   c4ac723104dd31395c78312c51f819ca raw "$S100"
install PLANC-2BANK-F00:BRF   SYSTEM "$S/PLANC-2BANK-F00.BRF"   11de4f18f49cca8e9c244a88b004de6f raw "$S100"
install MON-CALL-1B-A00:BRF   SYSTEM "$S/MON-CALL-1B-A00.BRF"   11859876b418455f24cc21ae2c709bf7 raw "$S100"
install MON-CALL-2B-A00:BRF   SYSTEM "$S/MON-CALL-2B-A00.BRF"   c34ba3462e2f3c541668bbb57726241d raw "$S100"
install MON-CALL-NAMES-A:DATA SYSTEM "$S/MON-CALL-NAMES-A.DATA" 2723b9400d0f3bf6e17d669d6c5e5233 raw "$S100"
install INTRF1B:BRF           SYSTEM "$S/INTRF1B.BRF"           c9f6c58040521344cc8eef51acd32adb raw "$S100"
install VTMR:BRF              SYSTEM "$S/VTMR.BRF"              428303cf02fd76abf36dab9b046c3996 raw "$S100"
install VTMDATA:BRF           SYSTEM "$S/VTMDATA.BRF"           acb9719ec0a898613c24d6afcf5afc06 raw "$S100"
install VTMARR:BRF            SYSTEM "$S/VTMARR.BRF"            f6df5a61159b71d70fccad068881531a raw "$S100"
install SCREEN:SYMB           SYSTEM "$S/SCREEN.SYMB"           40ef032602f59af01388fb0bb1870d19 raw "$S100"

# -- XMSG for PLANC (ND-10609): both machines -----------------------------------------------
X="${XMSG_DIR:-$S}"
install XMP-100-1-B02:BRF     SYSTEM "$X/XMP-100-1-B02.BRF"     4b47b0708f0d317d67aeec60810e49e3 raw "$XMSG_FROM"
install XMP-100-2-B02:BRF     SYSTEM "$X/XMP-100-2-B02.BRF"     37f83adc3516926a8a96af901a60cc1c raw "$XMSG_FROM"
install XMP-500-B02:NRF       SYSTEM "$X/XMP-500-B02.NRF"       9d5679a9ffb3f8543eb7b5f246255e83 raw "$XMSG_FROM"
install XMP-B02:DEFS          SYSTEM "$NEW_PLANC/tests/corpus/include/XMP-B02.DEFS" 4ce9333d3a17c0da6c3de0089eae0945 text "$CORP"
install XMP-B02:IMPT          SYSTEM "$NEW_PLANC/tests/corpus/include/XMP-B02.IMPT" 70dd5748e83447f2a5ac5278a0185e78 text "$CORP"

# -- ND-500: libraries and the linker job files the base pack does not have -----------------
install PLANC-LIB-F00:NRF     SYSTEM "$R/PLANC-LIB-F00.NRF"     df9daeb9733969b6a388f08a6e872b80 raw "$R500"
install MON-CALL-LIB-A00:NRF  SYSTEM "$S/MON-CALL-LIB-A00.NRF"  4ce5407fe3c0486f3e5e42582c961361 raw "$S100"
install COBOL-85-LIB:NRF      SYSTEM "$R/COBOL-85-LIB.NRF"      c3a8c2b00fc5d2496ec32c0fac1adade raw "$R500"
install INTERF:NRF            SYSTEM "$STAGE/floppy/INTERF.NRF" c2f324b0c249a01cfb0e721f8b113ddd raw "$FLOP"
install LINKER-AUTO-5ASM:JOB  SYSTEM "$R/LINKER-AUTO-5ASM.JOB"  b7c26de30e41f11a3696c0214e7abd8e raw "$R500"
install LINKER-AUTO-ADA:JOB   SYSTEM "$R/LINKER-AUTO-ADA.JOB"   e4de24db5b16fb53b85efc287f06a91e raw "$R500"
install LINKER-AUTO-BASC:JOB  SYSTEM "$R/LINKER-AUTO-BASC.JOB"  df9553b66134d8c7207a4763c63f16eb raw "$R500"
install LINKER-AUTO-COB:JOB   SYSTEM "$R/LINKER-AUTO-COB.JOB"   c6976c821968a33f29d27e2b31861a1d raw "$R500"
install LINKER-AUTO-COR:JOB   SYSTEM "$R/LINKER-AUTO-COR.JOB"   06cf373bf004194f16eccb567690691c raw "$R500"
install LINKER-AUTO-PASC:JOB  SYSTEM "$R/LINKER-AUTO-PASC.JOB"  21ae9d8830aaaf5bad6d7d6de2ae6ba4 raw "$R500"
install LINKER-AUTO-SIMU:JOB  SYSTEM "$R/LINKER-AUTO-SIMU.JOB"  ba2325fd1fb2fc781090f8a298e22112 raw "$R500"

# -- PLANC-100 I01, under its own names, only if the loose files were given ------------------
I01_NOTE="not installed: PLANC_I01_DIR was not given"
if [ $HAVE_I01 -eq 1 ]; then
    fa="$(find_i01 PLANC-100-A-I01 PROG)"; fb="$(find_i01 PLANC-100-B-I01 PROG)"
    f1="$(find_i01 PLANC-1BANK-I01 BRF)";  f2="$(find_i01 PLANC-2BANK-I01 BRF)"
    fh="$(find_i01 PLANC-I HELP)"
    if [ -z "$fa" ] || [ -z "$fb" ] || [ -z "$f1" ] || [ -z "$f2" ] || [ -z "$fh" ]; then
        say "PLANC_I01_DIR does not hold all five I01 files - PLANC-100 I01 is left out"
        I01_NOTE="not installed: $PLANC_I01_DIR does not hold all five files"
    else
        install PLANC-100-A-I01:PROG SYSTEM "$fa" 5545a832eefcbd58d05580e8dbdec68c raw "$I01"
        install PLANC-100-B-I01:PROG SYSTEM "$fb" b5cd8969289f7c54a7027f5f5819888a raw "$I01"
        install PLANC-1BANK-I01:BRF  SYSTEM "$f1" a1d5d2be3f5a1346bb5120dd018f15de raw "$I01"
        install PLANC-2BANK-I01:BRF  SYSTEM "$f2" 853fb4175dde635dbbf49eed461055d0 raw "$I01"
        install PLANC-I:HELP         SYSTEM "$fh" 20e148d3526397e2b053ef6a29f6d28f raw "$I01"
        I01_NOTE="installed"
    fi
fi

# -- the work user: a linker job of our own and small programs to try the tools with --------
# These are ours, not Norsk Data's; their sums are not fixed here. The same source goes on
# twice where both compilers read it: with parity for PLANC-100, without for PLANC-500.
own() {  # own SINTRAN-NAME HOSTFILE PARITY
    local name="$1" file="$2" parity="$3" tmp
    [ -f "$file" ] || die "file of this repository missing: $file"
    tmp="$STAGE/put/$ND_WORK_USER.${name/:/.}"
    tr -d '\r' < "$file" | sed 's/$/\r/' > "$STAGE/own"   # SINTRAN text: CR LF line ends
    if [ "$parity" = "text" ]; then
        even "$STAGE/own" "$tmp" || die "python3 could not set the parity of $name"
    else
        cp "$STAGE/own" "$tmp" || die "cannot copy $file"
    fi
    "$NDTOOL" --put "$tmp" "$ND_WORK_USER/$name" "$IMG" < /dev/null > "$STAGE/put.log" 2>&1 \
        || die "ndtool could not put $name on the pack: $(tail -1 "$STAGE/put.log")"
    printf '%s\t%s\t%s\t%s\t%s\t%s\n' "$name" "$ND_WORK_USER" "$(stat -c %s "$tmp")" "$(md5of "$tmp")" "$parity" \
        "tools/image/files of this repository (ours)" >> "$MANIFEST"
    NFILES=$((NFILES+1))
}
own LINKER-AUTO-PLNC:JOB "$HERE/files/LINKER-AUTO-PLNC.JOB" raw
own HELLO100:PLNC        "$HERE/files/HELLO100.PLNC"        text
own HELLO500:PLNC        "$HERE/files/HELLO500.PLNC"        raw
own MCALL100:PLNC        "$HERE/files/MCALL.PLNC"           text
own MCALL500:PLNC        "$HERE/files/MCALL.PLNC"           raw

# ---- 5. take every file off the pack again and compare ------------------------------------
say "checking $NFILES files on the pack"
while IFS=$'\t' read -r name user size sum parity from; do
    base="${name/:/.}"; back="$STAGE/back/$user"; mkdir -p "$back"
    "$NDTOOL" -x -o "$back" -F "$user/$name" "$IMG" < /dev/null > "$STAGE/back.log" 2>&1
    if [ ! -f "$back/$base" ]; then
        echo "  MISSING on the pack: ($user)$name" >&2; FAILED=1; continue
    fi
    got="$(md5of "$back/$base")"
    if [ "$parity" = "base" ]; then
        want="$sum"
    else
        want="$(md5of "$STAGE/put/$user.$base")"
    fi
    if [ "$got" != "$want" ]; then
        echo "  DIFFERENT on the pack: ($user)$name (MD5 $got, expected $want)" >&2; FAILED=1
    fi
done < "$MANIFEST"
[ $FAILED -eq 0 ] || { echo "make-nd-planc-img: the pack does not hold what was put - image NOT good" >&2; exit 3; }

"$NDTOOL" --fsck "$IMG" < /dev/null > "$OUT/fsck.txt" 2>&1
FSCK_RC=$?

# ---- 6. the machine description ------------------------------------------------------------
cat > "$OUT/machine.ini" <<EOF
# Written by make-nd-planc-img.sh: an ND-120/CX that boots ND-PLANC.IMG, with the shared memory,
# the octobus card and one ND-5000 CPU, as in ND5000.ini of the nd100x repository. No telnet
# port, no floppy, no SCSI disk: nothing that another running emulator could also hold.
[machine]
# CPU type 5 in GetSystemInfo (MON 262B), without which PROMAN prints "Nucleus not started" on the
# console about 90 s after boot (lane2-lib.sh).
cpu = ND120CX
fpp = 32

[controller.smd.0]
enabled = yes
disk0 = ND-PLANC.IMG

[terminals]
enabled = 5, 6, 7, 8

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

rm -rf "$STAGE/src100" "$STAGE/floppy" "$STAGE/back"

# ---- 7. the one step that needs SINTRAN itself: the standard domains ------------------------
# DEFINE-STANDARD-DOMAIN is a command of the ND-500 monitor and must be given by user SYSTEM
# (the install note ND500-DOMAIN-INSTALL, section 3c). On this pack the definition is kept
# over a restart (measured: docs/image/verification.md). The pack is booted under nd100x, the
# two commands are typed, the monitor's own list is read back, and the emulator is stopped by
# the PIDs nd-session.sh recorded. If any part of this does not answer as expected the build
# stops here and says so; nothing is put in its place.
SES="$HERE/nd-session.sh"
ses() { bash "$SES" "$@" < /dev/null; }
step7_fail() {
    ses stop "$OUT" > "$STAGE/stop.txt" 2>&1
    echo "make-nd-planc-img: step 7 (standard domains) did NOT work: $*" >&2
    echo "make-nd-planc-img: console text is in $OUT/session.log; $(cat "$STAGE/stop.txt")" >&2
    echo "make-nd-planc-img: the files are on the pack, the standard domains are NOT defined" >&2
    exit 4
}
[ -x "${ND100X:-$HOME/repos/nd100x/build/bin/nd100x}" ] \
    || die "nd100x not found: ${ND100X:-$HOME/repos/nd100x/build/bin/nd100x} (set ND100X) - step 7 cannot run, the standard domains are NOT defined"
say "booting the pack to define the standard domains PLANC-500 and LINKER"
ses start "$OUT" 600 || step7_fail "the emulator did not start"
ses expect "$OUT" "SINTRAN III RUNNING" 120 || step7_fail "SINTRAN did not come up in 120 s"
# The start-up job starts the servers; the MTAD server's message comes some seconds later and
# splits if typed into (as in lane2-lib.sh).
ses expect "$OUT" "MTAD server initiated" 60 || say "no MTAD server message within 60 s"
ses quiet "$OUT" 3 60
n=0; ok=0
while [ $n -lt 10 ]; do
    ses keys "$OUT" '\033'
    if ses expect "$OUT" "ENTER" 3; then ok=1; break; fi
    n=$((n+1))
done
[ $ok -eq 1 ] || step7_fail "no ENTER prompt after ESCAPE"
ses keys "$OUT" 'SYSTEM\r\r'
ses wait "$OUT" "@" 30 "OK" || step7_fail "log in as SYSTEM failed"
# The base's start-up job (initial commands -> (SYSTEM)LOAD-MODE:BATC) starts XMSG, the servers
# and the ND-500 swapper at every boot; nothing here may touch the ND-500 before it has ended.
SU="$(ses startup "$OUT" 300)" || step7_fail "the start-up job did not end in 300 s ($SU)"
say "$SU"
ses send "$OUT" "ND"
ses wait "$OUT" "ND-5000: " 60 || step7_fail "the ND-500 monitor gave no ND-5000: prompt"
ses send "$OUT" "DEFINE-STANDARD-DOMAIN PLANC-500,(DOMAIN-USER)PLANC-500-G00"
ses wait "$OUT" "ND-5000: " 60 || step7_fail "no prompt after DEFINE-STANDARD-DOMAIN PLANC-500"
ses send "$OUT" "DEFINE-STANDARD-DOMAIN LINKER,(DOMAIN-USER)LINKER-B01"
ses wait "$OUT" "ND-5000: " 60 || step7_fail "no prompt after DEFINE-STANDARD-DOMAIN LINKER"
ses send "$OUT" "LIST-STANDARD-DOMAINS"
ses wait "$OUT" "ND-5000: " 60 || step7_fail "no prompt after LIST-STANDARD-DOMAINS"
ses show "$OUT" > "$OUT/standard-domains.txt"
grep -a -q -E '^PLANC-500 +\(Standard domain is initialized\)' "$OUT/standard-domains.txt" \
    || step7_fail "PLANC-500 is not in the monitor's list (see $OUT/standard-domains.txt)"
grep -a -q -E '^LINKER +\(Standard domain is initialized\)' "$OUT/standard-domains.txt" \
    || step7_fail "LINKER is not in the monitor's list (see $OUT/standard-domains.txt)"
for d in PLANC-500-G00 LINKER-B01; do
    grep -a -q -F ":DOMAIN-USER)$d:DOM" "$OUT/standard-domains.txt" \
        || step7_fail "the standard domain does not point at (DOMAIN-USER)$d (see $OUT/standard-domains.txt)"
done
ses send "$OUT" "EXIT"
ses wait "$OUT" "@" 30 || step7_fail "no SINTRAN prompt after EXIT"
if [ "$I01_NOTE" = "installed" ]; then
    ses send "$OUT" "DUMP-PROGRAM-REENTRANT PLANC-100-I01 (SYSTEM)PLANC-100-A-I01,XPLANC1"
    ses wait "$OUT" "@" 120 || step7_fail "no prompt after DUMP-PROGRAM-REENTRANT PLANC-100-I01"
    ses send "$OUT" "LOAD-REENTRANT-SEGMENT (SYSTEM)PLANC-100-B-I01,XPLANC2"
    ses wait "$OUT" "@" 120 || step7_fail "no prompt after LOAD-REENTRANT-SEGMENT"
    ses send "$OUT" "LIST-REENTRANT"
    ses wait "$OUT" "@" 30 || step7_fail "no prompt after LIST-REENTRANT"
    ses show "$OUT" > "$OUT/reentrant.txt"
    grep -a -q -E 'PLANC-100-I01' "$OUT/reentrant.txt" \
        || step7_fail "PLANC-100-I01 is not in LIST-REENTRANT (see $OUT/reentrant.txt)"
    I01_NOTE="installed as PLANC-100-I01, two reentrant segments (SINTRAN's list is in $OUT/reentrant.txt)"
fi
ses send "$OUT" "LOGOUT"
ses expect "$OUT" "--EXIT--" 30 || step7_fail "no --EXIT-- after LOGOUT"
sleep 1
ses stop "$OUT" | sed 's/^/make-nd-planc-img: emulator /'
say "standard domains defined (the monitor's list is in $OUT/standard-domains.txt)"

say "PLANC-100 I01: $I01_NOTE"
say "file system check: exit $FSCK_RC (text in $OUT/fsck.txt)"
"$NDTOOL" -i "$IMG" < /dev/null | sed 's/^/  /'
"$NDTOOL" -u "$IMG" < /dev/null | grep -a -E " SYSTEM | DOMAIN-USER | $ND_WORK_USER " | sed 's/^/  /'
say "built: $IMG ($(stat -c %s "$IMG") bytes), $NFILES files listed in $MANIFEST"
say "next: verify-nd-planc-img.sh $OUT"
exit 0
