#!/bin/sh
#
# build-pdf.sh - Combine generated backend docs into a single PDF
#
# Usage: tools/build-pdf.sh [--outdir=DIR]
#
# Reads docs/pcc-nd100-backend/*.md, combines into one markdown file
# with internal cross-references and rendered Mermaid diagrams, then
# converts to PDF via pandoc + xelatex.
#
# Requires:
#   pandoc, xelatex (texlive-latex-base, texlive-latex-extra, lmodern)
#   mmdc (mermaid-cli) for diagram rendering

set -e

OUTDIR="docs/pcc-nd100-backend"
PDF_NAME="pcc-nd100-backend-reference.pdf"
MMDC=""

for arg in "$@"; do
	case "$arg" in
	--outdir=*) OUTDIR="${arg#--outdir=}" ;;
	*) echo "Usage: $0 [--outdir=DIR]"; exit 1 ;;
	esac
done

COMBINED="$OUTDIR/_combined.md"
PDF="$OUTDIR/$PDF_NAME"
IMGDIR="$OUTDIR/_diagrams"

# Find mmdc (mermaid-cli)
for candidate in \
	mmdc \
	"$HOME/.local/node_modules/.bin/mmdc" \
	/usr/local/bin/mmdc \
	./node_modules/.bin/mmdc; do
	if command -v "$candidate" >/dev/null 2>&1 || [ -x "$candidate" ]; then
		MMDC="$candidate"
		break
	fi
done

if [ -z "$MMDC" ]; then
	echo "WARNING: mmdc not found. Mermaid diagrams will be plain text." >&2
	echo "  Install: npm install @mermaid-js/mermaid-cli" >&2
fi

# mmdc renders through puppeteer, which only accepts the exact Chrome
# build its own release was pinned to.  If that build is not in the
# cache, mmdc fails every diagram.  Unless the caller already set
# PUPPETEER_EXECUTABLE_PATH, point puppeteer at the newest Chrome found
# in its cache directory so any installed build works.
if [ -n "$MMDC" ] && [ -z "$PUPPETEER_EXECUTABLE_PATH" ]; then
	PUPPETEER_CACHE="${PUPPETEER_CACHE_DIR:-$HOME/.cache/puppeteer}"
	CHROME_BIN="$(ls -d "$PUPPETEER_CACHE"/chrome/*/chrome-linux64/chrome 2>/dev/null \
	    | sort -V | tail -n 1)"
	if [ -n "$CHROME_BIN" ] && [ -x "$CHROME_BIN" ]; then
		PUPPETEER_EXECUTABLE_PATH="$CHROME_BIN"
		export PUPPETEER_EXECUTABLE_PATH
	fi
fi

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
14-regstrategy.md
glossary.md
"

# Diagram captions keyed by sequential index
diagram_caption() {
	case "$1" in
	1) echo "Compilation Pipeline: C Source to Assembly" ;;
	2) echo "Pass 1: Frontend Processing" ;;
	3) echo "Pass 2: Backend Code Generation" ;;
	4) echo "Template Matching Algorithm" ;;
	5) echo "ND-100 Register Model" ;;
	6) echo "OREG Formation Pipeline" ;;
	7) echo "Char Pointer Data Flow" ;;
	8) echo "cc2 Peephole Optimizer Pipeline" ;;
	9) echo "Register Emulation Strategy" ;;
	*) echo "Diagram $1" ;;
	esac
}

# Verify source files exist
for f in $FILES; do
	if [ ! -f "$OUTDIR/$f" ]; then
		echo "ERROR: $OUTDIR/$f not found. Run 'make docs' first." >&2
		exit 1
	fi
done

# ---- Phase 1: Render Mermaid diagrams to PNG ----

rm -rf "$IMGDIR"
mkdir -p "$IMGDIR"
DIAGRAM_COUNT=0

if [ -n "$MMDC" ]; then
	echo "Rendering Mermaid diagrams..."

	for f in $FILES; do
		filepath="$OUTDIR/$f"
		in_mermaid=0
		block=""

		while IFS= read -r line; do
			case "$in_mermaid" in
			0)
				if printf '%s' "$line" | grep -q '```mermaid'; then
					in_mermaid=1
					block=""
				fi
				;;
			1)
				if printf '%s' "$line" | grep -q '```'; then
					DIAGRAM_COUNT=$((DIAGRAM_COUNT + 1))
					mmdfile="$IMGDIR/diagram_${DIAGRAM_COUNT}.mmd"
					pngfile="$IMGDIR/diagram_${DIAGRAM_COUNT}.png"
					printf '%s\n' "$block" > "$mmdfile"
					errfile="$IMGDIR/diagram_${DIAGRAM_COUNT}.err"
					if "$MMDC" -i "$mmdfile" -o "$pngfile" \
					    -b white -w 2400 -s 2 >/dev/null 2>"$errfile"; then
						printf '  %d: %s (%s)\n' \
						    "$DIAGRAM_COUNT" \
						    "$(diagram_caption $DIAGRAM_COUNT)" \
						    "$f"
					else
						echo "  WARNING: Failed diagram $DIAGRAM_COUNT ($f)" >&2
						# Show the first real error line so the cause
						# (missing Chrome, syntax error) is visible.
						grep -m 1 -E 'Error|error' "$errfile" \
						    | sed 's/^/    /' >&2
						rm -f "$pngfile"
					fi
					rm -f "$errfile"
					in_mermaid=0
					block=""
				else
					if [ -z "$block" ]; then
						block="$line"
					else
						block="$block
$line"
					fi
				fi
				;;
			esac
		done < "$filepath"
	done

	echo "  Rendered $DIAGRAM_COUNT diagrams"
fi

# ---- Phase 2: Combine Markdown with diagram references ----

echo "Combining markdown files..."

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
---

HEADER

# Write preamble snippet: redefine 'plain' page style so chapter-opening
# pages and TOC pages get the same footer as regular pages.
# Loads fancyhdr itself since -H is inserted before header-includes.
PREAMBLE="$OUTDIR/_preamble.tex"
cat > "$PREAMBLE" << 'PREAMBLE_TEX'
\usepackage{fancyhdr}
\usepackage{listings}
\usepackage{graphicx}
\usepackage{grffile}
\usepackage{float}
\usepackage[export]{adjustbox}

\lstset{basicstyle=\ttfamily\small, breaklines=true}

\pagestyle{fancy}
\fancyhead[L]{}
\fancyhead[C]{}
\fancyhead[R]{\nouppercase{\leftmark}}
\fancyfoot[L]{\small PCC ND-100 Backend Reference}
\fancyfoot[C]{}
\fancyfoot[R]{\thepage}
\renewcommand{\headrulewidth}{0.4pt}
\renewcommand{\footrulewidth}{0.4pt}

% Redefine 'plain' style used on chapter-opening and TOC pages
\fancypagestyle{plain}{%
  \fancyhf{}%
  \fancyfoot[L]{\small PCC ND-100 Backend Reference}%
  \fancyfoot[R]{\thepage}%
  \renewcommand{\headrulewidth}{0pt}%
  \renewcommand{\footrulewidth}{0.4pt}%
}

% Dark blue monospaced text for code blocks (assembly, template strings)
\usepackage{fancyvrb}
\definecolor{codeblue}{HTML}{0D47A1}
\definecolor{codebg}{HTML}{F5F5F5}

% Restyle verbatim (used by pandoc for untagged code blocks)
\RecustomVerbatimEnvironment{verbatim}{Verbatim}{%
  formatcom=\color{codeblue},
  fontsize=\small,
  frame=single,
  rulecolor=\color{codebg},
  fillcolor=\color{codebg},
  framesep=4pt,
  xleftmargin=6pt,
  xrightmargin=6pt
}

% TOC layout: pandoc report class maps # -> chapter, ## -> section,
% ### -> subsection.  Template headings (###) produce subsection TOC
% entries like "5.0.208" that need a wide number column.
% Keep indentation tight to avoid snake/staircase effect.
\usepackage{tocloft}
\setlength{\cftchapindent}{0em}
\setlength{\cftchapnumwidth}{2em}
\setlength{\cftsecindent}{2em}
\setlength{\cftsecnumwidth}{2.5em}
\setlength{\cftsubsecindent}{2.5em}
\setlength{\cftsubsecnumwidth}{6em}

% Title page has no header/footer
\AtBeginDocument{\thispagestyle{empty}}
PREAMBLE_TEX

diagram_idx=0

for f in $FILES; do
	filepath="$OUTDIR/$f"
	in_mermaid=0
	skip_nav=0

	while IFS= read -r line; do
		# Skip navigation bars: lines between --- markers that contain nav links
		if [ "$skip_nav" = "0" ] && printf '%s' "$line" | grep -q '^---$'; then
			# Peek: nav bars always have [< or < Start on the next meaningful line
			skip_nav=1
			nav_buf="$line"
			continue
		fi
		if [ "$skip_nav" = "1" ]; then
			if printf '%s' "$line" | grep -qE '^\[<|^< Start|^End >'; then
				# This is a nav line, skip it
				continue
			elif printf '%s' "$line" | grep -q '^---$'; then
				# Closing --- of nav bar, skip and resume
				skip_nav=0
				continue
			else
				# Not a nav bar after all, emit the buffered ---
				printf '%s\n' "$nav_buf" >> "$COMBINED"
				skip_nav=0
				# Fall through to process this line normally
			fi
		fi

		case "$in_mermaid" in
		0)
			if printf '%s' "$line" | grep -q '```mermaid'; then
				in_mermaid=1
				diagram_idx=$((diagram_idx + 1))
				pngfile="$IMGDIR/diagram_${diagram_idx}.png"
				if [ -n "$MMDC" ] && [ -f "$pngfile" ]; then
					abspath="$(cd "$(dirname "$pngfile")" && pwd)/$(basename "$pngfile")"
					caption="$(diagram_caption $diagram_idx)"
					# Use max width so wide diagrams shrink to fit
					# but narrow ones don't stretch
					printf '\n\\begin{figure}[H]\n' >> "$COMBINED"
					printf '\\centering\n' >> "$COMBINED"
					printf '\\includegraphics[max width=\\textwidth,max height=0.85\\textheight,keepaspectratio]{%s}\n' \
					    "$abspath" >> "$COMBINED"
					printf '\\caption{%s}\n' "$caption" >> "$COMBINED"
					printf '\\end{figure}\n\n' >> "$COMBINED"
				fi
			else
				# Apply link transformations
				printf '%s\n' "$line" | sed \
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
				    -e 's/\](14-regstrategy\.md)/](#register-emulation-strategy)/g' \
				    -e 's/\](glossary\.md)/](#pcc-glossary)/g' \
				    >> "$COMBINED"
			fi
			;;
		1)
			if printf '%s' "$line" | grep -q '```'; then
				in_mermaid=0
				if [ -z "$MMDC" ] || [ ! -f "$IMGDIR/diagram_${diagram_idx}.png" ]; then
					printf '*(Mermaid diagram not rendered -- install mmdc)*\n\n' \
					    >> "$COMBINED"
				fi
			else
				# If no mmdc, emit mermaid source as plain code
				if [ -z "$MMDC" ] || [ ! -f "$IMGDIR/diagram_${diagram_idx}.png" ]; then
					printf '%s\n' "$line" >> "$COMBINED"
				fi
			fi
			;;
		esac
	done < "$filepath"

	printf '\n\\newpage\n\n' >> "$COMBINED"
done

# ---- Phase 3: Generate PDF ----

echo "Generating PDF..."

pandoc "$COMBINED" \
	-o "$PDF" \
	--pdf-engine=xelatex \
	--highlight-style=tango \
	-H "$PREAMBLE" \
	-V mainfont="DejaVu Sans" \
	-V monofont="DejaVu Sans Mono" \
	2>&1 | grep -v "Could not parse YAML" || true

# Clean up intermediate files
rm -f "$COMBINED" "$PREAMBLE"
rm -rf "$IMGDIR"

echo "Generated: $PDF"
ls -lh "$PDF"
