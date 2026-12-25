/* MAC-C - the public mac_* entry points
 * Split out of the former single mac.c; see mac_internal.h.
 */
#include "mac_internal.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

/* ---------------------------------------------------------------------- */
/* public API                                                              */
/* ---------------------------------------------------------------------- */

/* Frees the module lists of forward-reference chains (g_pending) and
 * literal references (g_litrefs) and empties them.                     */
static void free_module_lists(void)
{
    for (pending *p = g_pending; p != NULL; )
    {
        pending *next = p->next;
        for (mac_fixup *f = p->chain; f != NULL; )
        {
            mac_fixup *fnext = f->next;
            free(f);
            f = fnext;
        }
        free(p);
        p = next;
    }
    g_pending = NULL;
    for (litref *r = g_litrefs; r != NULL; )
    {
        litref *next = r->next;
        free(r);
        r = next;
    }
    g_litrefs = NULL;
}

void mac_init(mac_state *st)
{
    memset(st, 0, sizeof(*st));
    st->lo_used = 0xFFFF;
    st->hi_used = 0x0000;
    st->cond_active = true;
    st->parity_check = true;   /* parity check is on at the start         */
    st->write_mode = false;    /* MAC starts with write mode off          */
    st->dup_literals = false;  /* literals are shared unless )9LITR is set */
    st->brf_off = 1;           /* BRF: places counted from 1 until an absolute location line */
    st->ev_off = 1;
    st->next_off = 1;
    /* the lists of the previous assembly (one assembly at a time) */
    free_module_lists();

    /* install the byte-verified permanent symbol table */
    for (size_t i = 0; i < MAC_PERMSYM_COUNT; i++)
    {
        mac_sym *s = (mac_sym *)calloc(1, sizeof(mac_sym));
        sym_norm(MAC_PERMSYM[i].name, s->name);
        s->value = MAC_PERMSYM[i].value;
        s->defined = true;
        s->permanent = true;
        s->cls = MAC_PERMSYM[i].cls;
        s->next = st->symtab;
        st->symtab = s;
    }
}

/* Frees what an assembly allocated: the symbol table, the macro bodies, and
 * the module lists of forward-reference chains (g_pending) and literal
 * references (g_litrefs). The two lists are module state shared by every
 * mac_state, the same as mac_init resets them, so one assembly at a time:
 * mac_free of one state also drops the pending lists of any other.
 * Streams are not closed here; mac_close_streams does that (call it first).
 * The state may be passed to mac_init again afterwards.                  */
void mac_free(mac_state *st)
{
    for (mac_sym *s = st->symtab; s != NULL; )
    {
        mac_sym *next = s->next;
        free(s);
        s = next;
    }
    st->symtab = NULL;
    for (int i = 0; i < st->nmacros; i++)
    {
        free(st->macros[i].body);
        st->macros[i].body = NULL;
    }
    st->nmacros = 0;
    free_module_lists();
    free(st->sm_lines);
    st->sm_lines = NULL;
    st->sm_nlines = 0;
    free(st->al_addr);
    st->al_addr = NULL;
    free(st->al_word);
    st->al_word = NULL;
    st->al_cap = 0;
}

void mac_define(mac_state *st, const char *name, uint16_t value)
{
    mac_sym *s = sym_intern(st, name);
    if (!sym_take_local(st, s))
    {
        return;
    }
    s->value = value;
    s->defined = true;
    s->def_seq = ++st->def_seq;
    mac_fixup **head = pending_chain_for(s);
    sym_resolve_fixups(st, s, head);
}

void mac_reference_mark(mac_state *st, const char *name)
{
    /* create as undefined so eval_mark() sees it as a true library mark */
    (void)sym_intern(st, name);
}

bool mac_assemble_file(mac_state *st, const char *spec)
{
    /* the source stream's default type is :SYMB, so ")9ASSM TSS1" opens
     * TSS1:SYMB -> TSS1.SYMB on the host                                  */
    char path[512];
    nd_path(spec, path, sizeof(path), "SYMB", true);
    FILE *f = fopen(path, "rb");
    if (f == NULL)
    {
        fprintf(stderr, "cannot open %s\n", path);
        return false;
    }
    /* own the name for the duration of this file so diagnostics from
     * nested )9ASSM levels cannot reference a dead stack buffer.
     * (strdup is not declared by -std=c99, so copy by hand.)             */
    size_t plen = strlen(path);
    char *owned = (char *)malloc(plen + 1);
    if (owned == NULL)
    {
        fclose(f);
        return false;
    }
    memcpy(owned, path, plen + 1);
    const char *prev_file = st->cur_file;
    int prev_line = st->cur_line;
    st->cur_file = owned;
    st->cur_line = 0;
    st->end_of_file_seen = false;

    char line[1024];
    while (fgets(line, sizeof(line), f) != NULL)
    {
        /* Strip the ND parity bit (bit 7) from every ingested source byte.
         * The 1973 tape files carry 8-bit bytes with odd/even parity in bit 7
         * (see archive/README.md); the derived src/ copies were produced by
         * exactly this operation:  perl -pe 's/(.)/chr(ord($1)&0x7f)/ge'.
         * Doing it here means mac-c can assemble the parity-set ORIGINALS in
         * archive/ directly, and it is a strict NO-OP on the already-stripped
         * src/ copies (their bytes are all <0200), so the golden dumps are
         * byte-for-byte unaffected. Source text is 7-bit ASCII throughout —
         * including inside '..' strings and #ab char constants — so clearing
         * bit 7 never destroys a legitimate source character. (The 0x9D->0x1D
         * caveat in archive/README concerns the LIST *dump* files, not source.)
         *
         * We stop at the fgets NUL terminator; a genuine 0200 byte would strip
         * to NUL, but source files contain none (only the ASYMB/BSYMB dumps
         * carry the 0200 leader, and those are never assembled).            */
        for (char *p = line; *p != '\0'; ++p)
            *p = (char)((unsigned char)*p & 0x7f);
        st->lines_read++;
        mac_line(st, line);
        if (st->end_of_file_seen)
        {
            /* )LINE / )9EXIT returns control to the console. Set MACTRACE
             * to see which line ended each stream - useful when a nested
             * )9ASSM appears to swallow the rest of its caller.           */
            if (getenv("MACTRACE") != NULL)
            {
                fprintf(stderr, "[trace] %s ended at line %d\n",
                        path, st->cur_line);
            }
            break;
        }
    }
    if (getenv("MACTRACE") != NULL)
    {
        fprintf(stderr, "[trace] leaving %s after %d lines, cond_active=%d\n",
                path, st->cur_line, (int)st->cond_active);
    }
    fclose(f);
    st->cur_file = prev_file;
    st->cur_line = prev_line;
    free(owned);
    return true;
}

void mac_list_symbols(mac_state *st, FILE *out)
{
    /* Archived ASYMB:SYMB format: right-justified 5-char name, '=', 6-digit
     * octal value. Non-permanent, defined symbols only, in definition
     * order (we reverse the intrusive list which is newest-first).         */
    /* count */
    int count = 0;
    for (mac_sym *s = st->symtab; s != NULL; s = s->next)
    {
        if (!s->permanent && s->defined)
        {
            count++;
        }
    }
    mac_sym **arr = (mac_sym **)calloc((size_t)(count > 0 ? count : 1),
                                       sizeof(mac_sym *));
    int idx = count;
    for (mac_sym *s = st->symtab; s != NULL; s = s->next)
    {
        if (!s->permanent && s->defined)
        {
            arr[--idx] = s; /* reverse newest-first into definition order */
        }
    }
    for (int i = 0; i < count; i++)
    {
        fprintf(out, "%5s=%06o\n", arr[i]->name, arr[i]->value);
    }
    free(arr);
}

uint16_t sym_lookup_value(mac_state *st, const char *name)
{
    mac_sym *s = sym_find(st, name);
    return (s != NULL && s->defined) ? s->value : 0;
}

bool sym_is_defined(mac_state *st, const char *name)
{
    mac_sym *s = sym_find(st, name);
    return (s != NULL && s->defined);
}

void mac_report_undefined(mac_state *st, FILE *out)
{
    int n = 0;
    for (mac_sym *s = st->symtab; s != NULL; s = s->next)
    {
        if (!s->defined)
        {
            fprintf(out, "UNDEFINED: %s\n", s->name);
            n++;
        }
    }
    if (n == 0)
    {
        fprintf(out, "no undefined symbols\n");
    }
}

int mac_check_undefined_opcodes(mac_state *st)
{
    /* Turn every "flagged but still undefined" opcode-position symbol into a
     * hard error. This runs AFTER the whole build so genuine forward
     * references (undefined when first seen, defined later) have already
     * cleared their defined flag and are skipped here. See the flagging site
     * in assemble_stmt() for the full rationale.                            */
    int n = 0;
    for (mac_sym *s = st->symtab; s != NULL; s = s->next)
    {
        if (s->defined)
        {
            continue;
        }
        /* mac_err increments st->errors, so main() returns non-zero and the
         * build FAILS instead of shipping a silently-corrupt image. Two cases:
         *   - used_as_opcode : undefined symbol in the OPCODE position
         *     (e.g. "RGDIV ST" in a non-N10 build).
         *   - used_as_operand: undefined symbol consumed as the VALUE OPERAND
         *     of a defined instruction (e.g. "SAT STR1" -> silently SAT 0,
         *     the STR->XTR rename casualty). Both are silent-miscompile bugs
         *     that the golden ADDRESS dumps cannot see (word count unchanged). */
        /* the message names the place of the first use (mac.h, use_line), not
         * the end of the source, where the check runs */
        const char *save_file = st->cur_file;
        int save_line = st->cur_line;
        if (s->use_line != 0)
        {
            st->cur_file = s->use_file;
            st->cur_line = s->use_line;
        }
        if (s->used_as_opcode)
        {
            mac_err(st, "undefined instruction:", s->name);
            n++;
        }
        else if (s->used_as_operand)
        {
            mac_err(st, "undefined operand:", s->name);
            n++;
        }
        st->cur_file = save_file;
        st->cur_line = save_line;
    }
    return n;
}

bool mac_open_asm_listing(mac_state *st, const char *path)
{
    FILE *f = fopen(path, "w");
    if (f == NULL)
    {
        return false;
    }
    st->asm_list = f;
    st->own_asm_list = true;
    st->al_n = 0;
    st->al_depth = 0;
    fprintf(f, "%-16s %-7s %-*s %-14s %-8s %s\n", "source", "addr",
            6 * 7 - 1, "emitted words (octal)", "ascii", "symbol", "statement");
    fprintf(f, "%-16s %-7s %-*s %-14s %-8s %s\n", "----------------",
            "------", 6 * 7 - 1,
            "-----------------------------------------",
            "--------------", "--------", "---------");
    return true;
}

bool mac_open_src_map(mac_state *st, const char *path)
{
    /* binary mode: the same bytes on every host (text mode on Windows
     * writes CR LF; test [21] compares the bytes)                         */
    FILE *f = fopen(path, "wb");
    if (f == NULL)
    {
        return false;
    }
    st->src_map = f;
    st->own_src_map = true;
    st->al_n = 0;
    st->al_depth = 0;
    /* '#' lines are skipped by the reader (libsymbols mapfile.c) */
    fprintf(f, "# Source map for the nd100x DAP debugger, written by mac -S\n");
    fprintf(f, "# Format: filename:line -> address (octal)\n\n");
    return true;
}

bool mac_src_map_lines(mac_state *st, const char *text, const char *source,
                       const char *mapfile)
{
    FILE *f = fopen(mapfile, "r");
    if (f == NULL)
    {
        return false;
    }
    size_t cap = 1024, n = 0;
    int *lines = (int *)malloc(cap * sizeof(int));
    int v;
    while (lines != NULL && fscanf(f, "%d", &v) == 1)
    {
        if (n == cap)
        {
            int *grown = (int *)realloc(lines, cap * 2 * sizeof(int));
            if (grown == NULL)
            {
                break;
            }
            lines = grown;
            cap *= 2;
        }
        lines[n++] = v;
    }
    fclose(f);
    if (lines == NULL)
    {
        return false;
    }
    free(st->sm_lines);
    st->sm_lines = lines;
    st->sm_nlines = n;
    st->sm_text = text;
    st->sm_source = source;
    return true;
}

void mac_close_streams(mac_state *st)
{
    /* write the buffered -L and -S rows now that every fixup has been applied */
    asm_list_flush(st);
    brf_write(st);
    if (st->own_brf && st->brf != NULL)
    {
        fclose(st->brf);
    }
    st->brf = NULL;
    st->own_brf = false;
    free(st->bev);
    st->bev = NULL;
    st->nbev = st->capbev = 0;
    free(st->bev_at);
    st->bev_at = NULL;
    if (st->own_asm_list && st->asm_list != NULL)
    {
        fclose(st->asm_list);
    }
    st->asm_list = NULL;
    st->own_asm_list = false;
    if (st->own_src_map && st->src_map != NULL)
    {
        fclose(st->src_map);
    }
    st->src_map = NULL;
    st->own_src_map = false;
    free(st->sm_lines);
    st->sm_lines = NULL;
    st->sm_nlines = 0;
    if (st->own_listing && st->listing != NULL)
    {
        fclose(st->listing);
    }
    if (st->own_object && st->object != NULL)
    {
        fclose(st->object);
    }
    if (st->own_punch && st->punch != NULL)
    {
        fclose(st->punch);
    }
    st->listing = NULL;
    st->object = NULL;
    st->punch = NULL;
    st->own_listing = false;
    st->own_object = false;
    st->own_punch = false;
}

/* ---------------------------------------------------------------------- */
/* editor metadata (mac --grammar)                                         */
/* ---------------------------------------------------------------------- */

/* Writes what the assembler knows about the words of MAC as one JSON text:
 * the permanent symbols (MAC_PERMSYM, decoded from the real MAC.BPUN) with
 * their octal value and statement class, and the ) commands it acts on (the
 * dispatch table RCMD in mac_stmt.c). The editor colouring is made from this
 * (docs/plan-npl-mac-editor.md, D6), so it cannot drift from what the
 * assembler reads. Names are plain 7-bit ASCII with no
 * quote or backslash, so they are written as they are.                    */
void mac_write_grammar(FILE *out)
{
    static const char *const cls_name[] = { "plain", "mri", "jump8", "arg8" };
    fprintf(out, "{\n  \"language\": \"mac\",\n");
    fprintf(out, "  \"comment\": \"%%\",\n  \"commandChar\": \")\",\n");
    fprintf(out, "  \"libraryMarkChar\": \"\\\"\",\n  \"statementSeparator\": \";\",\n");
    fprintf(out, "  \"permanentSymbols\": [");
    for (size_t i = 0; i < MAC_PERMSYM_COUNT; i++)
    {
        fprintf(out, "%s{\"text\": \"%s\", \"value\": \"%06o\", \"class\": \"%s\"}",
                i ? ",\n    " : "\n    ", MAC_PERMSYM[i].name,
                (unsigned)MAC_PERMSYM[i].value, cls_name[MAC_PERMSYM[i].cls]);
    }
    fprintf(out, "\n  ],\n  \"commands\": [");
    for (size_t i = 0; i < mac_command_count(); i++)
    {
        fprintf(out, "%s\"%s\"", i ? ", " : "", mac_command_name(i));
    }
    /* )LINE ends the stream before the table is consulted (mac_line_inner) */
    fprintf(out, ", \")LINE\"]\n}\n");
}
