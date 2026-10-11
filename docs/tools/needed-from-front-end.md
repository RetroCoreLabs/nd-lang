# What the tools need from the front end and do not have yet

The linter and the language server use the front end through `src/fe/planc.h` only. That
header hands out tokens, diagnostics and the data layout. It does not hand out symbols:
what a name is, where it was declared, what it is bound to at a place in the text. Three
features of the language server and six old lint rules wait for that.

Until the functions below exist the server does not offer the three features in its
capabilities, and answers a request for one with JSON-RPC error -32601 and the text
"<method> is not available: the front end library does not hand out symbols yet".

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

## 2. The functions asked for

To be added to `planc.h`. Everything a call hands out is owned by the `planc_result` and
freed by `planc_free`, as with the tokens.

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

## 3. What each one unlocks

| feature | needs |
|---|---|
| `textDocument/documentSymbol` (the outline) | `planc_symbol_count`, `planc_symbol_get` (`kind`, `name`, `parent`, the two ranges, `file` = 0) |
| `textDocument/hover` | `planc_symbol_at`, then `type_text` and `file_name` |
| `textDocument/definition` | `planc_symbol_at`, then `file_name` and the place of the name |
| semantic tokens that tell a routine, a type, a parameter and a constant apart (today every name is `variable`) | `planc_symbol_at` for each name token |
| lint: two exported names equal in 7 characters on the ND-100 (old rules 6 and 53) | `exported`, `alias`, `name` |
| lint: `EXPORT` of a name nothing defines; `IMPORT` that differs from the exporter (old rules 54, 55) | `exported`, `imported`, `kind`, `type_text` of both files |
| lint: a flag set in an `ON ROUTINEERROR` block and never read (old rule 19); `CASE` on a name without a range (old rule 16) | not covered by the functions above: these need the uses of a name and its type as data, which would be a second request once the first is in |

Related, and already noted in `lint-rules.md`: 17 mistakes for which the old linter names a
message of the real compiler and the front end says nothing today.
