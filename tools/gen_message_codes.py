#!/usr/bin/env python3
"""Writes docs/tools/message-codes.md: every code of the PLANC front end's message table.

The table is src/planc/fe/messages.c (plan C16): one entry per message with its fixed code
(PLANC001 ...), the form of the real compiler's text (<...> for a word the message puts in),
a plain sentence (the long help of planc --explain), the modern text, the modern text for an
empty word, and the help line. The code a message is SHOWN with (C004, F1003) is the number
of its id in the enum planc_diag_id of src/planc/fe/planc.h, read from there. The page is made from that file only, so it cannot say something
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


HEADER = "src/planc/fe/planc.h"


def enum_values():
    """The value of every PLANC_D_ name of the enum planc_diag_id, as C counts them."""
    with open(os.path.join(ROOT, HEADER), encoding="utf-8") as f:
        text = f.read()
    at = text.find("typedef enum", text.find("PLANC_SEV_ERROR"))
    end = text.find("} planc_diag_id;", at)
    body = re.sub(r"/\*.*?\*/", " ", text[at:end], flags=re.S)
    values = {}
    nxt = 0
    for m in re.finditer(r"(PLANC_D_\w+)\s*(?:=\s*(\d+))?", body):
        if m.group(2) is not None:
            nxt = int(m.group(2))
        values[m.group(1)] = nxt
        nxt += 1
    if not values:
        raise SystemExit(f"gen_message_codes: no planc_diag_id found in {HEADER}")
    return values


def cell(s):
    """A Markdown table cell: | and backslash kept as text, <...> shown as text."""
    s = s.replace("\\", "\\\\").replace("|", "\\|")
    return s.replace("<", "&lt;").replace(">", "&gt;")


def make_page():
    with open(os.path.join(ROOT, SOURCE), encoding="utf-8") as f:
        text = f.read()
    table = entries(text, "static const planc_message table[] = {")
    ids = enum_values()
    f_forms = {ident: s[0] for ident, s in entries(text, "} f_forms[] = {")}
    lines = [
        "# PLANC message codes",
        "",
        "<!-- Made by tools/gen_message_codes.py from src/planc/fe/messages.c. Do not edit by hand:",
        "     change the table and run the script again. -->",
        "",
        "Every message of the PLANC front end has a fixed code. The compiler, the linter and the",
        "language server take the texts of a message from one table, `src/planc/fe/messages.c`:",
        "the real compiler's text and the modern text with its help. The language server sends",
        "the shown code (C004) in the `code` field of each diagnostic, and with",
        "`messages: \"nd\"` the PLANCnnn code as before. A code is never given to another",
        "message; PLANC031 is retired.",
        "",
        "- **Real text** is the text the real compiler (PLANC-500 G) prints. `<...>` stands for a",
        "  name or a word that is put in. A text in brackets means the real compiler has no text",
        "  for the case and the message is ours.",
        "- **ND-100 text** is given where PLANC-100 F prints another text.",
        "- **Shown** is the code a message is shown with: `error[C004]: ...` in the modern messages,",
        "  the `[C004]` of `planc --lint --messages nd`, and what `planc --explain` takes (the",
        "  PLANCnnn code works there too). It is C and three digits for a message with the real",
        "  compiler's text, F and four digits for one of ours; a message the front end marks as",
        "  not from the compiler is shown with F and the same number.",
        "- **Modern text** is what the compiler, the linter and the language server print by",
        "  default; `<...>` is the word taken from the real text. When that word is empty the",
        "  **Empty word** text is printed instead. **Help** is the help line (none when empty).",
        "- **Long help** is what `planc --explain CODE` prints below the modern text.",
        "",
        "## The two forms",
        "",
        "By default (`--messages modern`):",
        "",
        "```",
        "ASSIGN.PLNC:3:3: error[C004]: 'B' is not declared",
        " 3 |   B := 1",
        "   |   ^",
        "help: declare it before it is used, for example 'INTEGER : B'",
        "```",
        "",
        "With `--messages nd` (the compiler, `planc --lint`) or the language server setting",
        "`initializationOptions.messages = \"nd\"` (VS Code: `planc.messages`), every message",
        "with the real compiler's text, as before: `ASSIGN.PLNC:3: NOT PREVIOUSLY DECLARED \"B\"`.",
        "Every comparison with the real compilers uses this form.",
        "",
        "A few words of a syntax message have a text and help of their own, because they are",
        "operators PLANC does not have: `:=` (\"PLANC assigns with 'value =: name'\", and the",
        "help `write '1 =: B'` made from a source line of the form `name := value`), `<>` and",
        "`=<`; and the word END OF STATEMENT (\"the statement ends before it is complete\").",
        "",
        "## Knock-on messages",
        "",
        "The real compiler often gives several messages for one mistake. The modern form leaves",
        "out the ones that only follow from an earlier message; `--messages nd` keeps them all.",
        "The rules (`planc_messages_knock_on`, src/planc/fe/messages.c), with \"earlier\" in the",
        "order the compiler gives the messages:",
        "",
        "1. **One statement, one error.** A statement is a source line, or a part of a line between",
        "   `;` (`1 =: a ; 2 =: b`). When a statement has an error, only its first error is shown,",
        "   and the warnings and later errors of the statement are left out: after the first error",
        "   the parser reads the rest of the statement as something else (`B := 1` with B not",
        "   declared: B is read as the type of a declaration, so EXPECTS \":\" and IDENTIFIER",
        "   ALREADY SPECIFIED/DECLARED \":=\" follow). Kept beside the first error: one message",
        "   about an operator PLANC does not have (`:=`, `<>`, `=<`), because the operator is a",
        "   mistake of its own and the first error can come from it (`IF n <> 5`: the test is",
        "   read as `n` alone, which is no BOOLEAN).",
        "2. **INISTACK INVOCATION MISSING once.** The compiler gives it on every statement of the",
        "   main program before INISTACK and again on its ENDROUTINE (parse.c, the note above the",
        "   INISTACK check). Only the first is shown. It takes no part in rule 1: it is about the",
        "   main program, not the statement it stands on.",
        "3. **MISPLACED STATEMENT \"ENDMODULE\" after a broken module.** The compiler gives it at",
        "   ENDMODULE when the main program ended without INISTACK or the module's name was taken",
        "   (module_broken in parse.c); after one of those errors it is left out.",
        "",
        "A left-out error still counts: the exit status and `planc --counts` are the same in both",
        "forms. Limits: a `;` inside `'...'` is not counted as a statement end, and other comment",
        "or string forms are not looked at; in the compiler, a message in an included file is",
        "taken as part 0 of its line.",
        "",
        f"{len(table)} codes.",
        "",
        "| Code | Shown | Real text | ND-100 text | Modern text | Empty word | Help | Long help |",
        "|---|---|---|---|---|---|---|---|",
    ]
    for ident, s in table:
        if len(s) != 6:
            raise SystemExit(f"gen_message_codes: entry {ident} has {len(s)} strings, not 6")
        code, real, plain, modern, bare, helpline = s
        if ident not in ids:
            raise SystemExit(f"gen_message_codes: {ident} is not in planc_diag_id ({HEADER})")
        shown = (f"F{ids[ident]:04d}" if real.startswith("(") else f"C{ids[ident]:03d}")
        f_text = f_forms.get(ident, "")
        lines.append(f"| {code} | {shown} | `{real}` | {('`' + f_text + '`') if f_text else ''} | "
                     f"{cell(modern)} | {cell(bare)} | {cell(helpline)} | {cell(plain)} |")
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
