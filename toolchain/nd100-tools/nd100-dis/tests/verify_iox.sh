#!/bin/bash
#
# verify_iox.sh - verify IOX device annotations for thumbwheel variants.
#
# An "IOX n" instruction encodes as octal 0164000 + n (n = device offset,
# bits 0-10).  Stored big-endian on the ND-100; nd100-dis raw mode reads
# little-endian, so we byte-swap.  This script crafts one IOX word per test
# address, disassembles it, and prints the annotation.
#
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
DIS="${SCRIPT_DIR}/../nd100-dis"

# annotate <octal-addr> : disassemble a single IOX word for that device addr.
# The immediate IOX instruction only has an 11-bit address field (0..03777);
# addresses above that are reached via IOXT (T register) and cannot be encoded
# as a bare IOX, so we confirm the table entry directly instead.
annotate() {
	local oct="$1"
	local n=$((8#$oct))
	if [ "$n" -gt 2047 ]; then
		local tab
		tab=$(grep -E "\{ 0$oct," "${SCRIPT_DIR}/../iodevs.c" | head -1)
		local nm=$(echo "$tab" | sed -n 's/.*"\([^"]*\)".*/\1/p')
		printf '  %-10s -> [IOXT-only, >03777] table entry: %s\n' \
			"$oct" "${nm:-<none>}"
		return
	fi
	local word=$(( (8#164000) + n ))          # IOX opcode | addr
	local hi=$(( (word >> 8) & 0xff ))
	local lo=$(( word & 0xff ))
	# nd100-dis raw mode is little-endian -> emit lo,hi
	local bin="${SCRIPT_DIR}/.iox_one.bin"
	printf "$(printf '\\x%02x\\x%02x' "$lo" "$hi")" > "$bin"
	local line
	line=$("$DIS" "$bin" 2>&1 | grep -iE '\bIOX\b')
	rm -f "$bin"
	printf '  %-10s -> %s\n' "$oct" "${line#*IOX }"
}

echo "=== Thumbwheel variant annotations (address in octal) ==="
echo ""
echo "SMD (4 thumbwheel bases):"
for a in 1540 1550 0540 0550; do annotate "$a"; done
echo ""
echo "Winchester / Hawk CONFLICT (2 bases each, shared):"
for a in 0500 0510; do annotate "$a"; done
echo ""
echo "Floppy DMA / PIO CONFLICT (2 bases each, shared):"
for a in 1560 1570; do annotate "$a"; done
echo ""
echo "Ethernet (4 thumbwheel bases; addresses > 03777 = IOXT-only):"
for a in 140360 140364 140370 140374; do annotate "$a"; done
echo ""
echo "HDLC (5 thumbwheel bases):"
for a in 1640 1660 1700 1720 1740; do annotate "$a"; done
echo ""
echo "MagTape (2 thumbwheel bases):"
for a in 0520 0530; do annotate "$a"; done
echo ""
echo "RTC (3 thumbwheel bases):"
for a in 010 014 020; do annotate "$a"; done
echo ""
echo "ND-500 Interface (5 bases; 060 & 01060 conflict with NORD-50 regs,"
echo "                  0660 conflicts with a terminal):"
for a in 060 0660 0760 01060 0560; do annotate "$a"; done
echo ""
echo "=== Sample defined registers within a window ==="
annotate 1544      # SMD read status
annotate 010       # RTC read data
annotate 0500      # winchester/hawk offset 0
