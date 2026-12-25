#!/usr/bin/env python3
"""Generate the MkDocs page tree and navigation for the nd-lang documentation site.

Writes build-site/ (gitignored) from the Markdown files git tracks:

  build-site/docs/<repo path>.md     every page on the site, copied, with relative links
                                     rewritten (see "Links" below)
  build-site/docs/assets/            the site icon
  build-site/mkdocs.yml              INHERIT: ../docs-site/mkdocs.yml + the generated nav

The design is the one of the sibling repository nd500x (tools/gen_docs_site.py there).

Usage, from anywhere:
  python3 tools/gen_docs_site.py                      generate
  python3 tools/gen_docs_site.py --check              verify only, exit 1 on a gap
  python3 tools/gen_docs_site.py --include-untracked  also take untracked .md files
                                                      (local preview of new files; CI never needs it)
Then:
  mkdocs build --strict -f build-site/mkdocs.yml -d <a folder outside the checkout>

POLICY - what is on the site and where
--------------------------------------
Sections and their files are listed in SECTIONS below, in the order they appear in the
left-hand tree. A pattern is a git path or a glob; glob matches are sorted. A file a glob
matches that an earlier entry already placed is not placed twice.

OFF the site (OFF_SITE below), linked to github.com where a page points at them:
  .claude/                 instructions for AI sessions, not documentation
  vscode/README.md         the older PLANC-only extension, to be removed (docs/TODO.md 1.3)

A tracked .md that no pattern covers makes --check fail, so a new document is placed on
purpose, never by accident.

Links
-----
A relative link whose target is on the site stays relative (the site keeps the repository
tree; README.md becomes index.md). A relative link to anything else that exists in the
repository (source, tests, LICENSE, an off-site page) becomes a github.com blob/tree URL.
Anything that resolves to nothing is left alone, so `mkdocs build --strict` reports it.
Images referenced from a page on the site are copied along with it.

Lists after a label
-------------------
github.com lets a list start on the line right after a paragraph; Python-Markdown needs a
blank line first and otherwise runs the items into the paragraph. The copy inserts that
blank line, outside code fences only, so the site shows the list the author saw on github.com.
"""
import fnmatch
import os
import re
import shutil
import subprocess
import sys
import urllib.parse

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
OUT = os.path.join(ROOT, "build-site")
GITHUB = "https://github.com/RetroCoreLabs/nd-lang"
BRANCH = "master"

# ---------------------------------------------------------------------------
# Policy
# ---------------------------------------------------------------------------
# (title, entries). An entry is a pattern string, a (title, pattern) pair, or a nested
# (title, entries) section.
SECTIONS = [
    ("Home", ["README.md"]),
    ("User guide", [
        "docs/guide/index.md",
        ("Languages", [
            "docs/guide/lang-planc.md",
            "docs/guide/lang-npl.md",
            "docs/guide/lang-mac.md",
            "docs/guide/lang-nd100-asm.md",
            "docs/guide/lang-nd500-asm.md",
        ]),
        ("Tools", ["docs/guide/tool-*.md"]),
        ("Programs on sintranx", [
            "docs/programs/index.md",
            "docs/programs/manual-test-plan.md",
            "docs/programs/*.md",
        ]),
    ]),
    ("Getting started", [
        "docs/setup-new-machine.md",
        "docs/how-it-builds.md",
        ("VS Code extension", [
            "vscode-npl/README.md",
            "vscode-npl/CHANGELOG.md",
            ("Using the editor", [
                "docs/plugin/index.md",
                "docs/plugin/writing-code.md",
                "docs/plugin/reading-code.md",
                "docs/plugin/errors-and-lint.md",
                "docs/plugin/features.md",
            ]),
            "docs/editor-features.md",
            "docs/manual-testing-vscode.md",
        ]),
    ]),
    ("Tutorials", [
        ("PLANC tutorial", [
            "docs/tutorial/index.md",
            "docs/tutorial/[0-9]*.md",
            "docs/tutorial/*.md",
        ]),
        ("NPL tutorial", [
            "docs/tutorial-npl/index.md",
            "docs/tutorial-npl/README.md",
            "docs/tutorial-npl/[0-9]*.md",
            "docs/tutorial-npl/*.md",
        ]),
    ]),
    ("PLANC", [
        ("The language", ["docs/spec/*.md"]),
        ("Front end and IR", [
            "docs/frontend-design.md",
            "docs/ir.md",
            "docs/algorithms.md",
            "docs/debug-types.md",
        ]),
        ("ND-500 back end", ["docs/be-nd500/*.md"]),
        ("ND-100 back end", ["docs/be-nd100/design.md", "docs/be-nd100/*.md"]),
        ("PC back end and runtime", ["docs/host/design.md", "docs/host/*.md"]),
        ("Linter and language server", ["docs/tools/*.md"]),
        ("Chat programs", ["docs/chat/status.md"]),
    ]),
    ("NPL", [
        "docs/npl/language.md",
        "docs/npl/architecture.md",
        "docs/npl/*.md",
    ]),
    ("Linker", [
        "docs/ndlink-design.md",
        "docs/ndlink/*.md",
    ]),
    ("The real ND tools", [
        "docs/real-compiler-faults.md",
        "tools/oracle/README.md",
        "tools/planc-check/README.md",
        "tools/oracle/README-ND100.md",
        "tests/corpus/README.md",
        "tests/corpus/ndchat/README.md",
        ("Disk image with both PLANC tool chains", [
            "tools/image/README.md",
            "tools/image/nd500-c-include/README.md",
            "docs/image/*.md",
        ]),
    ]),
    ("Measurements", ["docs/measurements/*.md"]),
    # toolchain/: the host tools, each with its own history and licence (toolchain/README.md).
    # Per tool: README, its docs, then its internal notes (tests, src, examples) under "Notes".
    ("Toolchain", [
        "toolchain/README.md",
        ("nd100-as (ND-100 assembler)", [
            ("Additions beyond the assembler manual", "toolchain/nd100/nd100-tools/docs/nd100-as-additions.md"),
            ("Notes", ["toolchain/nd100/nd100-as/*.md"]),
        ]),
        ("nd100-tools (linker, dump, disassembler, libc, mkfs)", [
            "toolchain/nd100/nd100-tools/README.md",
            "toolchain/nd100/nd100-tools/docs/*.md",
            "toolchain/nd100/nd100-tools/*/README.md",
            ("Notes", ["toolchain/nd100/nd100-tools/*.md"]),
        ]),
        ("nd100-pcc (ND-100 C compiler)", [
            "toolchain/nd100/nd100-pcc/README.md",
            "toolchain/nd100/nd100-pcc/docs/README.md",
            "toolchain/nd100/nd100-pcc/docs/pcc-nd100-backend/*.md",
            ("Notes", ["toolchain/nd100/nd100-pcc/docs/[!o]*.md", "toolchain/nd100/nd100-pcc/arch/*.md"]),
            ("Older notes", ["toolchain/nd100/nd100-pcc/docs/old/*.md", "toolchain/nd100/nd100-pcc/*.md"]),
        ]),
        ("pcc-nd500 (ND-500 compiler, assembler, linker, tools)", [
            "toolchain/nd500/pcc-nd500/README.md",
            "toolchain/nd500/pcc-nd500/LICENSE-NOTES.md",
            "toolchain/nd500/pcc-nd500/docs/toolchain/*.md",
            "toolchain/nd500/pcc-nd500/docs/*.md",
            ("Notes", ["toolchain/nd500/pcc-nd500/src/*.md", "toolchain/nd500/pcc-nd500/tests/*.md",
                       "toolchain/nd500/pcc-nd500/examples/*.md", "toolchain/nd500/pcc-nd500/*.md"]),
        ]),
    ]),
    ("Project", [
        "docs/TODO.md",
        "docs/PLAN.md",
        "docs/plan-npl-mac-editor.md",
        "docs/plan-cross-compilers.md",
        "docs/plan-nd-dev-extension.md",
        "docs/screen-library-analysis.md",
        "docs/screen-library-design.md",
        "docs/snx-format.md",
        "docs/BUGS.md",
        "docs/plan-sintran-commands.md",
        "docs/sintran-commands-manual-differences.md",
        "docs/xmsg-kernel-architecture-2026-12-13.md",
        "docs/nd1xx-machine-setting-2026-12-18.md",
        "docs/entered-directories-2026-12-18.md",
        "docs/nd100x-ndmon-architecture-2026-12-19.md",
        "docs/ndmon-to-ndmonlib-2026-12-19.md",
        "docs/xmsg-link-interface-2026-12-19.md",
        "docs/sintran-guide-vs-sintranx-2026-12-19.md",
        "docs/time-manager-host-time-2026-12-19.md",
        "docs/ndfs-security-layer-2026-12-19.md",
        "docs/retrofs-retirement-analysis-2026-12-19.md",
        "docs/sintranx-ethernet-link-plan-2026-12-19.md",
        "docs/retrohub-to-retroio-migration-2026-12-20.md",
    ]),
]

OFF_SITE = [
    ".claude/*",
    "vscode/README.md",
    # put into the mon-usage work-list page by tools/mon-usage/mon_usage.py --checks, not a page of its own
    "tools/mon-usage/checks.md",
]

IMAGE_EXT = (".svg", ".png", ".jpg", ".jpeg", ".gif")

# The site icon, from the repository (DOCS-SITE.md section 0 rule 7): (repository path,
# path under build-site/docs/). docs-site/mkdocs.yml names the site paths as logo and favicon.
ICON_FILES = [
    ("assets/nd-lang.svg", "assets/nd-lang.svg"),
    ("assets/nd-lang-512.png", "assets/nd-lang-512.png"),
]


# ---------------------------------------------------------------------------
# Helpers
# ---------------------------------------------------------------------------
def git_files(include_untracked):
    cmd = ["git", "ls-files"]
    if include_untracked:
        cmd += ["--cached", "--others", "--exclude-standard"]
    out = subprocess.run(cmd, cwd=ROOT, check=True, capture_output=True, text=True).stdout
    return [line for line in out.splitlines() if line]


def md_universe(files):
    return sorted(f for f in files if f.endswith(".md")
                  and not f.startswith(("external/", "build")))


def match(pattern, universe):
    if any(c in pattern for c in "*?["):
        return sorted(f for f in universe if fnmatch.fnmatchcase(f, pattern))
    return [pattern] if pattern in universe else []


def page_title(repo_path):
    with open(os.path.join(ROOT, repo_path), encoding="utf-8", errors="replace") as fh:
        for line in fh:
            if line.startswith("# "):
                return re.sub(r"[`*_]", "", line[2:].strip())
    return os.path.splitext(os.path.basename(repo_path))[0]


def dest_path(repo_path):
    """Where a repository file lands under build-site/docs/."""
    if repo_path == "README.md":
        return "index.md"
    d, b = os.path.split(repo_path)
    b = b.replace(" ", "-")
    return os.path.join(d, b).replace(os.sep, "/") if d else b


def rel(from_dir, to_path):
    return os.path.relpath(to_path, from_dir or ".").replace(os.sep, "/")


# ---------------------------------------------------------------------------
# Navigation from the policy
# ---------------------------------------------------------------------------
def expand(entries, universe, used, problems, pathmap):
    nav = []
    for entry in entries:
        if isinstance(entry, tuple) and isinstance(entry[1], list):
            title, sub = entry
            nav.append({title: expand(sub, universe, used, problems, pathmap)})
            continue
        if isinstance(entry, tuple):
            title, pattern = entry
        else:
            title, pattern = None, entry
        files = match(pattern, universe)
        # An index or README that may or may not exist in a tutorial folder is optional;
        # every other pattern must match something, or the policy is out of date.
        optional = pattern.endswith(("/index.md", "/README.md")) and pattern.startswith("docs/tutorial")
        if not files and not optional:
            problems.append(f"policy pattern matches nothing: {pattern}")
        for f in files:
            if f in used:
                continue  # a glob repeating an earlier entry: the first placement wins
            used.add(f)
            nav.append({title or page_title(f): pathmap[f]})
    return nav


# ---------------------------------------------------------------------------
# Copy with link rewriting
# ---------------------------------------------------------------------------
LINK_RE = re.compile(r'(\]\()([^)\s]+)((?:\s+"[^"]*")?\))')
HTML_RE = re.compile(r'((?:href|src)=")([^"]+)(")')


def rewrite(text, src_repo, pathmap, extra_assets):
    src_dir = os.path.dirname(src_repo)
    dst_dir = os.path.dirname(pathmap[src_repo])

    def fix(target):
        if re.match(r"^[a-zA-Z][a-zA-Z0-9+.-]*:", target) or target.startswith(("#", "//")):
            return target
        path, _, anchor = target.partition("#")
        if not path:
            return target
        path = urllib.parse.unquote(path)
        if path.startswith("/"):
            resolved = path.lstrip("/")
        else:
            resolved = os.path.normpath(os.path.join(src_dir, path))
        resolved = resolved.replace(os.sep, "/")
        if resolved in pathmap:
            new = rel(dst_dir, pathmap[resolved])
        else:
            abs_path = os.path.join(ROOT, resolved)
            if os.path.isfile(abs_path) and resolved.lower().endswith(IMAGE_EXT):
                pathmap[resolved] = resolved
                extra_assets.add(resolved)
                new = rel(dst_dir, resolved)
            elif os.path.isdir(abs_path):
                new = f"{GITHUB}/tree/{BRANCH}/{resolved}"
            elif os.path.isfile(abs_path):
                new = f"{GITHUB}/blob/{BRANCH}/{resolved}"
            else:
                return target  # resolves to nothing: left alone, mkdocs --strict says so
        if " " in new and not new.startswith("http"):
            new = urllib.parse.quote(new)
        return new + ("#" + anchor if anchor else "")

    text = LINK_RE.sub(lambda m: m.group(1) + fix(m.group(2)) + m.group(3), text)
    text = HTML_RE.sub(lambda m: m.group(1) + fix(m.group(2)) + m.group(3), text)
    return text


LIST_ITEM = re.compile(r"^\s*([-*+]|\d+[.)])\s+")
FENCE = re.compile(r"^\s*(```|~~~)")


def blank_line_before_lists(text):
    out, prev, in_fence = [], "", False
    for line in text.split("\n"):
        if FENCE.match(line):
            in_fence = not in_fence
        elif (not in_fence and LIST_ITEM.match(line) and prev.strip()
              and not LIST_ITEM.match(prev) and not prev.startswith((" ", "\t", "|", "#"))):
            out.append("")
        out.append(line)
        prev = line
    return "\n".join(out)


def copy_file(src, dest):
    os.makedirs(os.path.dirname(dest), exist_ok=True)
    shutil.copyfile(src, dest)


def copy_pages(used, pathmap):
    extra = set()
    for repo_path in sorted(used):
        with open(os.path.join(ROOT, repo_path), encoding="utf-8", errors="replace") as fh:
            text = fh.read()
        text = rewrite(text, repo_path, pathmap, extra)
        text = blank_line_before_lists(text)
        dest = os.path.join(OUT, "docs", pathmap[repo_path])
        os.makedirs(os.path.dirname(dest), exist_ok=True)
        with open(dest, "w", encoding="utf-8", newline="\n") as fh:
            fh.write(text)
    for asset in sorted(extra):
        copy_file(os.path.join(ROOT, asset), os.path.join(OUT, "docs", asset))
    for repo_path, site_path in ICON_FILES:
        copy_file(os.path.join(ROOT, repo_path), os.path.join(OUT, "docs", site_path))
    return extra


def write_child_config(nav):
    """The child mkdocs.yml. Written by hand rather than with PyYAML, so the generator
    needs nothing but Python itself."""
    def q(s):
        return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'

    lines = [
        "# generated by tools/gen_docs_site.py; edit the policy there and regenerate",
        "INHERIT: ../docs-site/mkdocs.yml",
        "docs_dir: docs",
        "nav:",
    ]

    def emit(items, depth):
        pad = "  " * depth
        for item in items:
            (title, value), = item.items()
            if isinstance(value, list):
                lines.append(f"{pad}- {q(title)}:")
                emit(value, depth + 1)
            else:
                lines.append(f"{pad}- {q(title)}: {q(value)}")

    emit(nav, 1)
    with open(os.path.join(OUT, "mkdocs.yml"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("\n".join(lines) + "\n")


# ---------------------------------------------------------------------------
def main():
    check = "--check" in sys.argv
    include_untracked = "--include-untracked" in sys.argv
    # Pages made from the sources: docs/tools/message-codes.md from the message table
    # src/planc/fe/messages.c (tools/gen_message_codes.py). With --check a page that is not what
    # its source gives fails the check; else the page is written again first.
    gen = [sys.executable, os.path.join(ROOT, "tools", "gen_message_codes.py")]
    if subprocess.run(gen + (["--check"] if check else []), cwd=ROOT).returncode != 0:
        sys.exit(1)
    universe = md_universe(git_files(include_untracked))
    problems = []

    pathmap = {f: dest_path(f) for f in universe}
    used = set()
    nav = expand(SECTIONS, universe, used, problems, pathmap)

    off = set()
    for pat in OFF_SITE:
        off.update(match(pat, universe))
    for f in universe:
        if f not in used and f not in off:
            problems.append(f"tracked document not covered by the policy (add to SECTIONS or OFF_SITE): {f}")
    for f in sorted(used & off):
        problems.append(f"listed both in a section and in OFF_SITE: {f}")
    # Off-site pages are linked to github.com, not to a page that is not there.
    for f in off:
        del pathmap[f]

    for p in problems:
        print("gen_docs_site:", p, file=sys.stderr)
    print(f"gen_docs_site: {len(used)} pages in nav, {len(off)} off the site", file=sys.stderr)
    if problems:
        sys.exit(1)
    if check:
        sys.exit(0)

    if os.path.isdir(OUT):
        shutil.rmtree(OUT)
    os.makedirs(os.path.join(OUT, "docs"))
    extra = copy_pages(used, pathmap)
    # The theme override (docs-site/overrides/main.html); theme.custom_dir in
    # docs-site/mkdocs.yml is read relative to the child config in build-site/.
    shutil.copytree(os.path.join(ROOT, "docs-site", "overrides"), os.path.join(OUT, "overrides"))
    write_child_config(nav)
    print(f"gen_docs_site: wrote build-site/ ({len(extra)} images copied)", file=sys.stderr)


if __name__ == "__main__":
    main()
