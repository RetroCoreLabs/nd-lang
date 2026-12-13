#!/usr/bin/env python3
"""Writes docs/tools/message-codes.md: every code of the PLANC front end's message table.

The table is src/planc/fe/messages.c (plan C16): one entry per message with its fixed code
(PLANC001 ...), the form of the real compiler's text (<...> for a word the message puts in)
and a plain sentence. The page is made from that file only, so it cannot say something
the table does not. The language server sends the same code in a diagnostic's "code"
field (src/planc/lsp/server.c, publish_diagnostics).

Usage (from the repository root):
  python3 tools/gen_message_codes.py           write the page
  python3 tools/gen_message_codes.py --check   exit 1 when the page is not what the table gives

tools/gen_docs_site.py runs this script: with --check under its own --check, else to write.
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCE = "src/planc/fe/messages.c"
PAGE = "docs/tools/message-codes.md"

# A C string literal: "..." with backslash escapes.
STRING = re.compile(r'"((?:[^"\\\n]|\\.)*)"')


def c_string(body):
    """The text of a C string literal's body (the escapes the table uses: \\" and \\\\)."""
    out = []
    i = 0
    while i < len(body):
        c = body[i]
        if c == "\\" and i + 1 < len(body):
            n = body[i + 1]
            if n in "\"\\'":
                out.append(n)
            elif n == "n":
                out.append("\n")
            else:
                raise SystemExit(f"gen_message_codes: escape \\{n} in {SOURCE} is not read here")
            i += 2
            continue
        out.append(c)
        i += 1
    return "".join(out)


def strings_of(entry):
    """The strings of one brace entry; adjacent literals are joined as C joins them."""
    result = []
    pos = 0
    joined = None
    for m in STRING.finditer(entry):
        between = entry[pos:m.start()]
        if joined is not None and between.strip() == "":
            joined += c_string(m.group(1))
        else:
            if joined is not None:
                result.append(joined)
            joined = c_string(m.group(1))
        pos = m.end()
    if joined is not None:
        result.append(joined)
    return result


def entries(text, start_marker):
    """The brace entries of the array that starts at start_marker, as (id, strings)."""
    at = text.find(start_marker)
    if at < 0:
        raise SystemExit(f"gen_message_codes: {start_marker!r} not found in {SOURCE}")
    at = text.find("{", at + len(start_marker) - 1)
    end = text.find("};", at)
    body = text[at + 1:end]
    out = []
    depth = 0
    cur = None
    in_str = False
    i = 0
    while i < len(body):
        c = body[i]
        if in_str:
            if c == "\\":
                cur.append(body[i:i + 2])
                i += 2
                continue
            if c == '"':
                in_str = False
        elif c == '"':
            in_str = True
        elif c == "{":
            depth += 1
            if depth == 1:
                cur = []
                i += 1
                continue
        elif c == "}":
            depth -= 1
            if depth == 0:
                e = "".join(cur)
                ident = e.split(",", 1)[0].strip()
                out.append((ident, strings_of(e)))
                cur = None
                i += 1
                continue
        if cur is not None:
            cur.append(c)
        i += 1
    return out


def cell(s):
    """A Markdown table cell: | and backslash kept as text, <...> shown as text."""
    s = s.replace("\\", "\\\\").replace("|", "\\|")
    return s.replace("<", "&lt;").replace(">", "&gt;")


def make_page():
    with open(os.path.join(ROOT, SOURCE), encoding="utf-8") as f:
        text = f.read()
    table = entries(text, "static const planc_message table[] = {")
    f_forms = {ident: s[0] for ident, s in entries(text, "} f_forms[] = {")}
    lines = [
        "# PLANC message codes",
        "",
        "<!-- Made by tools/gen_message_codes.py from src/planc/fe/messages.c. Do not edit by hand:",
        "     change the table and run the script again. -->",
        "",
        "Every message of the PLANC front end has a fixed code. The compiler, the linter and the",
        "language server take the text of a message from one table, `src/planc/fe/messages.c`, and the",
        "language server sends the code in the `code` field of each diagnostic. A code is never",
        "given to another message; PLANC031 is retired.",
        "",
        "- **Real text** is the text the real compiler (PLANC-500 G) prints. `<...>` stands for a",
        "  name or a word that is put in. A text in brackets means the real compiler has no text",
        "  for the case and the message is ours.",
        "- **ND-100 text** is given where PLANC-100 F prints another text.",
        "- **Meaning** is a plain sentence about the message.",
        "",
        f"{len(table)} codes.",
        "",
        "| Code | Real text | ND-100 text | Meaning |",
        "|---|---|---|---|",
    ]
    for ident, s in table:
        if len(s) != 3:
            raise SystemExit(f"gen_message_codes: entry {ident} has {len(s)} strings, not 3")
        code, real, plain = s
        f_text = f_forms.get(ident, "")
        lines.append(f"| {code} | `{real}` | {('`' + f_text + '`') if f_text else ''} | "
                     f"{cell(plain)} |")
    lines.append("")
    return "\n".join(lines)


def main():
    page = make_page()
    path = os.path.join(ROOT, PAGE)
    if "--check" in sys.argv:
        try:
            with open(path, encoding="utf-8", newline="") as f:
                have = f.read().replace("\r\n", "\n")
        except FileNotFoundError:
            have = None
        if have != page:
            print(f"gen_message_codes: {PAGE} is not what {SOURCE} gives; "
                  "run python3 tools/gen_message_codes.py", file=sys.stderr)
            return 1
        print(f"gen_message_codes: {PAGE} is up to date", file=sys.stderr)
        return 0
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(page)
    print(f"gen_message_codes: wrote {PAGE}", file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())
