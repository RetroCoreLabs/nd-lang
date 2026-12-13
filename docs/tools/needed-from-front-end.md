# What the tools need from the front end

The linter and the language server use the front end through `src/planc/fe/planc.h` only. That
header hands out tokens, diagnostics, the data layout and - since 2026-10-12 - symbols:
what a name is, where it was declared, what it is bound to at a place in the text.

**State.** The three functions of section 2 are in the front end (`planc_symbol_count`,
`planc_symbol_get`, `planc_symbol_at`; unit tests `tests/unit/test_symbols.c`), and the
language server builds hover, go to definition and the outline on them (section 3). Where
what was built differs from what was first asked for is listed in section 2a. Still open:
the lint rules of the last three rows of the table in section 3 (old rule 6, one file, is
built as `L004`; rule 53 across files as `L005`).

## 1. Why the token list is not enough

**Outline (`textDocument/documentSymbol`).** The names after `MODULE`, `ROUTINE` and
`PROGRAM` look easy to pick out of the token list. They are not, and a wrong outline is
worse than none:

- a routine can be declared without the word `ROUTINE`, through a routine type:
  `TYPE rtnfamily = ROUTINE REAL, VOID (INTEGER WRITE)` and then `rtnfamily : myfirst`
  (RM 8447-8463, `docs/spec/routines-modules-commands.md` R-030). In tokens that line is
  the same as a data declaration;
- `ROUTINE VOID,VOID : rt2?` is a predeclaration with no body and no `ENDROUTINE`
  (RM 4588-4609), and `IMPORT (ROUTINE ... : name)` declares a routine that is somewhere
  else. Both have the word `ROUTINE` and neither is a routine of this file;
- text skipped by `$IF` is still in the token list (`docs/frontend-design.md` section 2).
  A header in each arm of a `$IF` with one shared `ENDROUTINE` cannot be paired up without
  knowing which arm was compiled;
- a macro call can expand to a header or an `ENDROUTINE`.

**Hover and go to definition.** Both need the declaration a name is bound to at a given
place: scopes, the ten-character rule, `IMPORT`, included files.

## 2. The functions

In `planc.h`, as first asked for (the text below is the request; section 2a says where the
header differs). Everything a call hands out is owned by the `planc_result` and freed by
`planc_free`, as with the tokens.

```c
typedef enum {
    PLANC_SYM_MODULE, PLANC_SYM_ROUTINE, PLANC_SYM_PROGRAM, PLANC_SYM_DATA,
    PLANC_SYM_CONSTANT, PLANC_SYM_TYPE, PLANC_SYM_PARAMETER, PLANC_SYM_FIELD,
    PLANC_SYM_LABEL, PLANC_SYM_ENUM_VALUE, PLANC_SYM_MACRO
} planc_symbol_kind;

typedef struct {
    planc_symbol_kind kind;
    const char *name;        /* as written in the declaration: not upper-cased, not cut
                                to ten characters                                        */
    const char *alias;       /* the ALIAS text, or NULL                                  */
    const char *type_text;   /* the declaration without its body, as source text on one
                                line, for hover: "ROUTINE VOID,INTEGER (INTEGER) : f(n)",
                                "INTEGER ARRAY : stack(0:200)"                           */
    const char *file_name;   /* name of the source the declaration is in (as
                                planc_diag.file)                                         */
    uint16_t    file;        /* as planc_token.file                                      */
    /* The name inside its declaration. */
    uint32_t    name_offset, name_length, name_line, name_column;
    /* The whole declaration. For a module, routine or program: from the first token of
     * the header to the end of ENDMODULE / ENDROUTINE. length is 0 if the end is missing. */
    uint32_t    decl_offset, decl_length, decl_line, decl_column;
    long        parent;      /* index of the module, routine or record it is declared
                                in, or -1 at the outer level                             */
    int         predeclared; /* 1: this entry is a "?" predeclaration                    */
    int         imported;    /* 1: declared by IMPORT                                    */
    int         exported;    /* 1: named in an EXPORT of its module                      */
} planc_symbol_info;

/* Every declaration that was compiled (not the ones in text skipped by $IF), in the
 * order of the source. */
size_t planc_symbol_count(const planc_result *res);
int    planc_symbol_get(const planc_result *res, size_t index, planc_symbol_info *out);

/* The declaration the name at this place is bound to: the index for planc_symbol_get,
 * or -1 if there is no name there or it is bound to nothing. `file` and `offset` are
 * as in planc_token. At the name inside a declaration the answer is that declaration. */
long planc_symbol_at(const planc_result *res, uint16_t file, uint32_t offset);
```

## 2a. Where the front end gives something else than was asked for

| asked for | what the front end gives | why |
|---|---|---|
| `name` as written for everything | a MACRO has its name in upper case, cut to ten characters, and `name_offset` / `name_length` are the place of the `$MACRO` command | the name of a macro is read out of the command line; it has no token of its own |
| `parent`: the module, routine or record | the module, the routine, or the `TYPE` a component or an enumeration value stands in. A component of a record type that has no name (`RECORD ... ENDRECORD : r1`) has the module or routine around it as its parent | a record type without a name has no entry to point at |
| `decl_*`: "the whole declaration" | the statement the declaration stands in (`INTEGER : a, b` is the declaration of both; a declaration inside `IMPORT ( ... )` is the whole `IMPORT` statement); a parameter and an enumeration value: the name alone; a module, routine or program with a body: heading to the end of its `ENDMODULE` / `ENDROUTINE`, length 0 if that is missing | - |
| `type_text` | as asked; a `TYPE` that runs over several lines (a record) is its first line; a parameter has the heading of its routine, an enumeration value its `TYPE` statement | - |
| `alias` | the ALIAS of the declaration, or the first ALIAS text of the `EXPORT` that names it | both forms exist (M-021, M-031) |
| - | one more field, `from_macro`: the declaration was made by the text of a macro call. `file` is then no source file; `file_name`, the lines and the columns are those of the call; the offsets are places in the text the call stands for | such a declaration has no place of its own in any source file |
| "in the order of the source" | in the order the compiler read them: the declarations of an included file stand where its `$INCLUDE` is | - |
| `planc_symbol_at` | as asked. A name predeclared with `?` gives the real declaration once that has come; a name in an `EXPORT` list gives the declaration that follows in the same module; a component named alone inside `USING` gives the component; a standard routine (`OUTPUT`, `ADDR`) gives -1 | - |

Not handed out: the uses of a name (find all references), and the type of a name as data.
With `lexer_only` there are no symbols.

## 3. What each one unlocks

| feature | needs |
|---|---|
| `textDocument/documentSymbol` (the outline) - **done** | `planc_symbol_count`, `planc_symbol_get` (`kind`, `name`, `parent`, the two ranges, `file` = 0) |
| `textDocument/hover` - **done** | `planc_symbol_at`, then `type_text` and `file_name` |
| `textDocument/definition` - **done** | `planc_symbol_at`, then `file_name` and the place of the name |
| `textDocument/completion` of record components - **done** | behind a record and ".": `planc_symbol_at` for the first name, then `planc_record_components` (follows POINTER and ARRAY to the record) for each step of `a.b.c`; inside `USING`: `planc_using_components` (the components of every record item of the USING blocks around a place, the later entry winning) |
| semantic tokens that tell a routine, a type, a parameter and a constant apart (today every name is `variable`) - not done | `planc_symbol_at` for each name token |
| lint: two exported names equal in 7 characters on the ND-100 (old rules 6 and 53) - **done**: rule 6 as `L004` (one file), rule 53 as `L005` (the files of one run) | `exported`, `alias`, `name` |
| lint: `EXPORT` of a name nothing defines; `IMPORT` that differs from the exporter (old rules 54, 55) - **done**: rule 54 is the front end's message, rule 55 is `L006` (one file) and `L007` (the files of one run, ND-100) | `exported`, `imported`, `kind`, `type_text` of both files |
| lint: a flag set in an `ON ROUTINEERROR` block and never read (old rule 19); `CASE` on a name without a range (old rule 16) | not covered by the functions above: these need the uses of a name and its type as data, which would be a second request once the first is in |

Related, and already noted in `lint-rules.md`: 17 mistakes for which the old linter names a
message of the real compiler and the front end says nothing today.
