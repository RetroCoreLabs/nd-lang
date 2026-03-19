#!/bin/sh
#
# build-pdf.sh - Combine generated backend docs into a single PDF
#
# Usage: tools/build-pdf.sh [--outdir=DIR]
#
# Reads docs/pcc-nd100-backend/*.md, combines into one markdown file
# with internal cross-references, then converts to PDF via pandoc.
#
# Requires: pandoc, xelatex (texlive-latex-base, texlive-latex-extra, lmodern)

set -e

OUTDIR="docs/pcc-nd100-backend"
PDF_NAME="pcc-nd100-backend-reference.pdf"

for arg in "$@"; do
	case "$arg" in
	--outdir=*) OUTDIR="${arg#--outdir=}" ;;
	*) echo "Usage: $0 [--outdir=DIR]"; exit 1 ;;
	esac
done

COMBINED="$OUTDIR/_combined.md"
PDF="$OUTDIR/$PDF_NAME"

# Ordered list of source files (index first, then numbered, then glossary)
FILES="
index.md
01-pipeline.md
02-two-pass.md
03-matching.md
04-templates.md
05-template-format.md
06-zzzcodes.md
07-functions.md
08-operators.md
09-registers.md
10-oreg.md
11-charptr.md
12-spill.md
13-peephole.md
glossary.md
"

# Verify source files exist
for f in $FILES; do
	if [ ! -f "$OUTDIR/$f" ]; then
		echo "ERROR: $OUTDIR/$f not found. Run 'make docs' first." >&2
		exit 1
	fi
done

echo "Combining markdown files..."

# Build combined markdown with pandoc metadata header
cat > "$COMBINED" << 'HEADER'
---
title: "PCC ND-100 Backend Reference"
subtitle: "Portable C Compiler -- Norsk Data ND-100 Cross-Compiler"
author: "Auto-generated from source by pcc-docgen"
documentclass: report
geometry:
  - margin=1in
  - a4paper
fontsize: 11pt
toc: true
toc-depth: 3
numbersections: true
colorlinks: true
linkcolor: "blue"
urlcolor: "blue"
header-includes:
  - \usepackage{fancyhdr}
  - \pagestyle{fancy}
  - \fancyhead[L]{PCC ND-100 Backend Reference}
  - \fancyhead[R]{\leftmark}
  - \fancyfoot[C]{\thepage}
  - \usepackage{listings}
  - \lstset{basicstyle=\ttfamily\small, breaklines=true}
---

HEADER

for f in $FILES; do
	# Read the file, apply transformations:
	# 1. Strip navigation bars (--- ... --- blocks with [< and >] links)
	# 2. Convert cross-file links to internal anchors:
	#    [text](06-zzzcodes.md#zA)  ->  [text](#za)
	#    [text](04-templates.md)    ->  [text](#template-table-reference-tablec)
	# 3. Convert mermaid code blocks to plain code (pandoc can't render them)
	# 4. Add page break between sections
	sed \
		-e '/^---$/,/^---$/{ /^\[<.*>]/d; /^< Start/d; /^End >/d; }' \
		-e 's/\](index\.md)/](#pcc-nd-100-backend-documentation)/g' \
		-e 's/\](01-pipeline\.md)/](#how-c-becomes-assembly)/g' \
		-e 's/\](02-two-pass\.md)/](#pass-1-pass-2-architecture)/g' \
		-e 's/\](03-matching\.md)/](#how-pcc-picks-templates)/g' \
		-e 's/\](04-templates\.md#\([^)]*\))/](#\1)/g' \
		-e 's/\](04-templates\.md)/](#template-table-reference-tablec)/g' \
		-e 's/\](05-template-format\.md)/](#how-to-read-template-assembly-strings)/g' \
		-e 's/\](06-zzzcodes\.md#\([^)]*\))/](#\1)/g' \
		-e 's/\](06-zzzcodes\.md)/](#zzzcode-reference-local2c)/g' \
		-e 's/\](07-functions\.md)/](#key-functions-inventory)/g' \
		-e 's/\](08-operators\.md)/](#operators-node-types-and-shapes)/g' \
		-e 's/\](09-registers\.md)/](#nd-100-register-model)/g' \
		-e 's/\](10-oreg\.md)/](#oreg-formation-pipeline)/g' \
		-e 's/\](11-charptr\.md)/](#char-pointer-system)/g' \
		-e 's/\](12-spill\.md)/](#spill-mechanism)/g' \
		-e 's/\](13-peephole\.md)/](#cc2-peephole-optimizer)/g' \
		-e 's/\](glossary\.md)/](#pcc-glossary)/g' \
		-e 's/```mermaid/```/g' \
		"$OUTDIR/$f" >> "$COMBINED"

	# Page break between files
	printf '\n\\newpage\n\n' >> "$COMBINED"
done

echo "Generating PDF..."

pandoc "$COMBINED" \
	-o "$PDF" \
	--pdf-engine=xelatex \
	--highlight-style=tango \
	-V mainfont="DejaVu Sans" \
	-V monofont="DejaVu Sans Mono" \
	2>&1 | grep -v "Could not parse YAML" || true

# Clean up intermediate file
rm -f "$COMBINED"

echo "Generated: $PDF"
ls -lh "$PDF"
