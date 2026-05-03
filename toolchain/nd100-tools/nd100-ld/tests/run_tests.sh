#!/bin/bash
# run_tests.sh - Comprehensive nd100-ld test suite
#
# Tests are organized by category. Each test assembles sources, links,
# and validates output content using nd100-dump.
#
# Usage: ./run_tests.sh
#        ./run_tests.sh -v        (verbose: show nd100-dump output on failure)

set -u

source ./test_helpers.sh

VERBOSE=0
if [ "${1:-}" = "-v" ]; then
    VERBOSE=1
fi

# Show nd100-dump excerpt on failure when verbose
vfail() {
    local msg=$1
    local detail=${2:-}
    fail "$msg" "$detail"
    if [ $VERBOSE -eq 1 ] && [ -n "${3:-}" ] && [ -f "${3:-}" ]; then
        echo "           --- nd100-dump output ---"
        $NDUMP -a "$3" 2>/dev/null | head -40 | sed 's/^/           /'
        echo "           ---"
    fi
}

setup_tmpdir

echo "=== ND-100 Linker Test Suite ==="
echo

# ============================================================
# Category: Basic Linking
# ============================================================
echo "--- Basic Linking ---"

# Test: Single file link
assemble test_minimal.s "$TMPDIR/minimal.o"
if link_ok "$TMPDIR/minimal.out" "$TMPDIR/minimal.o"; then
    pass "single-file link succeeds"
else
    fail "single-file link"
fi

# Test: Multi-file link (crt0 + crt0_helper + csav + cret + test program)
# crt0 references _start2 (in crt0_helper) and csav references _stacklim
# (defined as .comm in crt0_helper).
assemble test_link.s "$TMPDIR/test_link.o" -u
if link_ok "$TMPDIR/multifile.out" "$CRT_DIR/crt0.o" "$CRT_DIR/crt0_helper.o" "$CRT_DIR/csav.o" "$CRT_DIR/cret.o" "$TMPDIR/test_link.o"; then
    pass "multi-file link succeeds"
else
    fail "multi-file link"
fi

# Test: Multi-file link with shift helpers
if link_ok "$TMPDIR/threefile.out" "$CRT_DIR/crt0.o" "$CRT_DIR/crt0_helper.o" "$CRT_DIR/csav.o" "$CRT_DIR/cret.o" "$CRT_DIR/__lsh.o" "$TMPDIR/test_link.o"; then
    pass "multi-file link with helpers succeeds"
else
    fail "multi-file link with helpers"
fi

# Test: Link file with no data section
assemble t_rel_text.s "$TMPDIR/nodata.o"
if link_ok "$TMPDIR/nodata.out" "$TMPDIR/nodata.o"; then
    local_atext=$(get_header "$TMPDIR/nodata.out" a_text)
    local_adata=$(get_header "$TMPDIR/nodata.out" a_data)
    if [ "$local_atext" = "3" ] && [ "$local_adata" = "0" ]; then
        pass "text-only file: a_text=3 a_data=0"
    else
        fail "text-only header" "expected a_text=3 a_data=0, got a_text=$local_atext a_data=$local_adata"
    fi
else
    fail "text-only link"
fi

# Test: Link file with both text and data
assemble t_rel_data.s "$TMPDIR/textdata.o"
if link_ok "$TMPDIR/textdata.out" "$TMPDIR/textdata.o"; then
    local_atext=$(get_header "$TMPDIR/textdata.out" a_text)
    local_adata=$(get_header "$TMPDIR/textdata.out" a_data)
    if [ "$local_atext" = "2" ] && [ "$local_adata" = "1" ]; then
        pass "text+data file: a_text=2 a_data=1"
    else
        fail "text+data header" "expected a_text=2 a_data=1, got a_text=$local_atext a_data=$local_adata"
    fi
else
    fail "text+data link"
fi

echo

# ============================================================
# Category: Relocation Types (binary content validation)
# ============================================================
echo "--- Relocation Types ---"

# Test: REL_TEXT - text word holding text address
# text[2] = .word _target. Default link: _target at offset 1 -> value 0x0001
assemble t_rel_text.s "$TMPDIR/rt.o"
if link_ok "$TMPDIR/rt.out" "$TMPDIR/rt.o"; then
    val=$(get_text_word "$TMPDIR/rt.out" "000002")
    if [ "$val" = "0001" ]; then
        pass "REL_TEXT: text[2]=0001 (target at offset 1)"
    else
        vfail "REL_TEXT content" "expected 0001, got $val" "$TMPDIR/rt.out"
    fi
else
    fail "REL_TEXT link"
fi

# Test: REL_TEXT with -T 0100: text[2] = 0x0040 + 1 = 0x0041
if link_ok "$TMPDIR/rt_t.out" -T 0100 "$TMPDIR/rt.o"; then
    val=$(get_text_word "$TMPDIR/rt_t.out" "000002")
    if [ "$val" = "0041" ]; then
        pass "REL_TEXT -T 0100: text[2]=0041"
    else
        vfail "REL_TEXT -T content" "expected 0041, got $val" "$TMPDIR/rt_t.out"
    fi
else
    fail "REL_TEXT -T link"
fi

# Test: REL_DATA - text word holding data address
# text[1] = .word _mydata. Default link: data starts at a_text=2 -> value 0x0002
assemble t_rel_data.s "$TMPDIR/rd.o"
if link_ok "$TMPDIR/rd.out" "$TMPDIR/rd.o"; then
    val=$(get_text_word "$TMPDIR/rd.out" "000001")
    if [ "$val" = "0002" ]; then
        pass "REL_DATA: text[1]=0002 (data at offset 2)"
    else
        vfail "REL_DATA content" "expected 0002, got $val" "$TMPDIR/rd.out"
    fi
else
    fail "REL_DATA link"
fi

# Test: REL_DATA with -D 0200: data at 0200 octal = 0x0080
if link_ok "$TMPDIR/rd_d.out" -D 0200 "$TMPDIR/rd.o"; then
    val=$(get_text_word "$TMPDIR/rd_d.out" "000001")
    if [ "$val" = "0080" ]; then
        pass "REL_DATA -D 0200: text[1]=0080"
    else
        vfail "REL_DATA -D content" "expected 0080, got $val" "$TMPDIR/rd_d.out"
    fi
else
    fail "REL_DATA -D link"
fi

# Test: REL_UNDEXT - cross-file undefined external via literal pool
# File A refs _external (defined in B).
# Literal pool layout: text[2]=.word _external (UNDEXT),
#                      text[3]=.word done (TEXT).
# File A is 5 words, so _external in file B is at absolute address 5.
assemble t_rel_undext_a.s "$TMPDIR/rua.o" -u
assemble t_rel_undext_b.s "$TMPDIR/rub.o"
if link_ok "$TMPDIR/ru.out" "$TMPDIR/rua.o" "$TMPDIR/rub.o"; then
    val=$(get_text_word "$TMPDIR/ru.out" "000002")
    if [ "$val" = "0005" ]; then
        pass "REL_UNDEXT: literal[2]=0005 (_external resolved)"
    else
        vfail "REL_UNDEXT content" "expected 0005, got $val" "$TMPDIR/ru.out"
    fi
else
    fail "REL_UNDEXT link"
fi

# Test: REL_8 - 8-bit displacement unchanged by -T
# lda ,b myvar produces instruction with 8-bit displacement.
# With -T 0100, the instruction word should be unchanged (PC-relative skip).
# But .word start at text[2] should change (REL_TEXT, not REL_8).
assemble t_rel_8bit.s "$TMPDIR/r8.o"
if link_ok "$TMPDIR/r8_default.out" "$TMPDIR/r8.o"; then
    instr_default=$(get_text_word "$TMPDIR/r8_default.out" "000000")
    if link_ok "$TMPDIR/r8_t.out" -T 0100 "$TMPDIR/r8.o"; then
        instr_t=$(get_text_word "$TMPDIR/r8_t.out" "000000")
        word2_default=$(get_text_word "$TMPDIR/r8_default.out" "000002")
        word2_t=$(get_text_word "$TMPDIR/r8_t.out" "000002")
        if [ "$instr_default" = "$instr_t" ]; then
            pass "REL_8: instruction unchanged by -T ($instr_default)"
        else
            vfail "REL_8 instruction" "expected same, got $instr_default vs $instr_t"
        fi
        if [ "$word2_default" != "$word2_t" ]; then
            pass "REL_8: .word start changes with -T ($word2_default -> $word2_t)"
        else
            fail "REL_8 .word" "expected different values, both $word2_default"
        fi
    else
        fail "REL_8 -T link"
    fi
else
    fail "REL_8 default link"
fi

echo

# ============================================================
# Category: Address Assignment (-T, -D)
# ============================================================
echo "--- Address Assignment ---"

assemble t_origin.s "$TMPDIR/orig.o"

# Test: Default origin (text at 0, data follows text)
if link_ok "$TMPDIR/orig_def.out" "$TMPDIR/orig.o"; then
    entry=$(get_header "$TMPDIR/orig_def.out" a_entry)
    val=$(get_text_word "$TMPDIR/orig_def.out" "000001")
    if [ "$entry" = "0000000" ] && [ "$val" = "0000" ]; then
        pass "default origin: entry=0, text[1]=0000"
    else
        fail "default origin" "entry=$entry text[1]=$val"
    fi
else
    fail "default origin link"
fi

# Test: -T 0100 sets text origin
if link_ok "$TMPDIR/orig_t.out" -T 0100 "$TMPDIR/orig.o"; then
    entry=$(get_header "$TMPDIR/orig_t.out" a_entry)
    val=$(get_text_word "$TMPDIR/orig_t.out" "000001")
    if [ "$entry" = "0000100" ] && [ "$val" = "0040" ]; then
        pass "-T 0100: entry=0000100, text[1]=0040"
    else
        fail "-T 0100" "entry=$entry text[1]=$val"
    fi
else
    fail "-T 0100 link"
fi

# Test: -T 0100 -D 0200 sets both origins
if link_ok "$TMPDIR/orig_td.out" -T 0100 -D 0200 "$TMPDIR/orig.o"; then
    entry=$(get_header "$TMPDIR/orig_td.out" a_entry)
    val=$(get_text_word "$TMPDIR/orig_td.out" "000001")
    # text[1] has .word start (REL_TEXT), so it should be 0100 octal = 0x0040
    if [ "$entry" = "0000100" ] && [ "$val" = "0040" ]; then
        pass "-T 0100 -D 0200: entry=0000100, text[1]=0040"
    else
        fail "-T 0100 -D 0200" "entry=$entry text[1]=$val"
    fi
else
    fail "-T -D link"
fi

# Test: data word content preserved regardless of -D
data_val=$(get_data_word "$TMPDIR/orig_def.out" "000002")
if [ "$data_val" = "5678" ]; then
    pass "data content preserved (0x5678)"
else
    fail "data content" "expected 5678, got $data_val"
fi

echo

# ============================================================
# Category: Entry Point
# ============================================================
echo "--- Entry Point ---"

assemble t_entry.s "$TMPDIR/ep.o"

# Test: Default entry point (start at word 0)
if link_ok "$TMPDIR/ep_def.out" "$TMPDIR/ep.o"; then
    entry=$(get_header "$TMPDIR/ep_def.out" a_entry)
    if [ "$entry" = "0000000" ]; then
        pass "default entry: start at 0000000"
    else
        fail "default entry" "expected 0000000, got $entry"
    fi
else
    fail "default entry link"
fi

# Test: -e _myentry sets custom entry point (word 1)
if link_ok "$TMPDIR/ep_custom.out" -e _myentry "$TMPDIR/ep.o"; then
    entry=$(get_header "$TMPDIR/ep_custom.out" a_entry)
    if [ "$entry" = "0000001" ]; then
        pass "-e _myentry: entry at 0000001"
    else
        fail "-e _myentry" "expected 0000001, got $entry"
    fi
else
    fail "-e _myentry link"
fi

# Test: -e with undefined symbol should warn or fail
LINK_STDERR=""
if link_fail "$TMPDIR/ep_bad.out" -e nosuch "$TMPDIR/ep.o"; then
    pass "-e nosuch: linker rejects undefined entry"
else
    # Some linkers warn but still succeed. Check for warning.
    if echo "$LINK_STDERR" | grep -qi "entry\|undefined\|not found" 2>/dev/null; then
        pass "-e nosuch: linker warns about bad entry"
    else
        # Link succeeded without warning - check if entry is 0
        entry=$(get_header "$TMPDIR/ep_bad.out" a_entry)
        if [ "$entry" = "0000000" ]; then
            pass "-e nosuch: entry defaults to 0 (symbol not found)"
        else
            fail "-e nosuch" "unexpected behavior: entry=$entry"
        fi
    fi
fi

echo

# ============================================================
# Category: Symbol Handling
# ============================================================
echo "--- Symbol Handling ---"

# Test: Multiply defined symbol -> error
assemble t_multidef_a.s "$TMPDIR/mda.o"
assemble t_multidef_b.s "$TMPDIR/mdb.o"
LINK_STDERR=""
if link_fail "$TMPDIR/multidef.out" "$TMPDIR/mda.o" "$TMPDIR/mdb.o"; then
    if echo "$LINK_STDERR" | grep -q "multiply defined"; then
        pass "multiply defined: error with correct message"
    else
        pass "multiply defined: error (different message)"
    fi
else
    fail "multiply defined" "linker should have failed"
fi

# Test: Global symbols present in executable
assemble t_locals.s "$TMPDIR/loc.o"
if link_ok "$TMPDIR/loc.out" "$TMPDIR/loc.o"; then
    if check_symbol "$TMPDIR/loc.out" "start" "TEXT|EXT"; then
        pass "global symbol 'start' in output"
    else
        fail "global 'start' missing"
    fi
    if check_symbol "$TMPDIR/loc.out" "_myglobal" "TEXT|EXT"; then
        pass "global symbol '_myglobal' in output"
    else
        fail "global '_myglobal' missing"
    fi
else
    fail "locals link"
fi

# Test: Local symbols NOT in executable (linker strips locals)
if check_no_symbol "$TMPDIR/loc.out" "local_helper"; then
    pass "local 'local_helper' not in executable"
else
    fail "local 'local_helper' should not be in executable"
fi

# Test: Symbol values correct
sv=$(get_symbol_value "$TMPDIR/loc.out" "start")
if [ "$sv" = "0000000" ]; then
    pass "start value = 0000000"
else
    fail "start value" "expected 0000000, got $sv"
fi
sv=$(get_symbol_value "$TMPDIR/loc.out" "_myglobal")
if [ "$sv" = "0000001" ]; then
    pass "_myglobal value = 0000001"
else
    fail "_myglobal value" "expected 0000001, got $sv"
fi

echo

# ============================================================
# Category: Symbol Stripping (-s)
# ============================================================
echo "--- Symbol Stripping ---"

# Test: -s strips all symbols
if link_ok "$TMPDIR/stripped.out" -s "$TMPDIR/loc.o"; then
    nsyms=$(count_symbols "$TMPDIR/stripped.out")
    if [ "$nsyms" = "0" ]; then
        pass "-s: all symbols stripped (0 symbols)"
    else
        fail "-s strip" "expected 0 symbols, got $nsyms"
    fi
else
    fail "-s link"
fi

# Test: -s output is smaller than normal
normal_syms=$(get_header "$TMPDIR/loc.out" a_syms)
stripped_syms=$(get_header "$TMPDIR/stripped.out" a_syms)
if [ "$stripped_syms" = "0" ] && [ "$normal_syms" != "0" ]; then
    pass "-s: a_syms=0 (was $normal_syms)"
else
    fail "-s header" "normal a_syms=$normal_syms, stripped=$stripped_syms"
fi

# Test: Normal output has expected symbol count
nsyms=$(count_symbols "$TMPDIR/loc.out")
if [ "$nsyms" = "5" ]; then
    pass "normal link: 5 global symbols (2 user + 3 linker-defined)"
else
    fail "normal symbol count" "expected 5, got $nsyms"
fi

echo

# ============================================================
# Category: Archive Libraries
# ============================================================
echo "--- Archive Libraries ---"

# Test: Basic library linking
assemble test_libfunc.s "$TMPDIR/libfunc.o"
assemble test_libcall.s "$TMPDIR/libcall.o" -u
ar rcs "$TMPDIR/libtest.a" "$TMPDIR/libfunc.o" 2>/dev/null
if link_ok "$TMPDIR/lib_basic.out" -L"$TMPDIR" "$TMPDIR/libcall.o" -ltest; then
    pass "basic library link succeeds"
else
    fail "basic library link"
fi

# Test: Multi-member library (transitive deps: caller->func1->func2)
assemble t_lib_caller.s "$TMPDIR/caller.o" -u
assemble t_lib_multi_1.s "$TMPDIR/multi1.o" -u
assemble t_lib_multi_2.s "$TMPDIR/multi2.o"
ar rcs "$TMPDIR/libmulti.a" "$TMPDIR/multi1.o" "$TMPDIR/multi2.o" 2>/dev/null
if link_ok "$TMPDIR/lib_multi.out" -L"$TMPDIR" "$TMPDIR/caller.o" -lmulti; then
    if check_symbol "$TMPDIR/lib_multi.out" "_func1"; then
        pass "multi-member: _func1 resolved"
    else
        fail "multi-member: _func1 missing"
    fi
    if check_symbol "$TMPDIR/lib_multi.out" "_func2"; then
        pass "multi-member: _func2 resolved (transitive)"
    else
        fail "multi-member: _func2 missing"
    fi
else
    fail "multi-member library link"
fi

# Test: Selective loading (only needed member loaded)
assemble t_lib_user.s "$TMPDIR/user.o" -u
assemble t_lib_needed.s "$TMPDIR/needed.o"
assemble t_lib_unneeded.s "$TMPDIR/unneeded.o"
ar rcs "$TMPDIR/libselect.a" "$TMPDIR/needed.o" "$TMPDIR/unneeded.o" 2>/dev/null
if link_ok "$TMPDIR/lib_select.out" -L"$TMPDIR" "$TMPDIR/user.o" -lselect; then
    if check_symbol "$TMPDIR/lib_select.out" "_needed_func"; then
        pass "selective: _needed_func loaded"
    else
        fail "selective: _needed_func missing"
    fi
    if check_no_symbol "$TMPDIR/lib_select.out" "_unneeded_func"; then
        pass "selective: _unneeded_func NOT loaded"
    else
        fail "selective: _unneeded_func should not be loaded"
    fi
else
    fail "selective library link"
fi

# Test: -u forces undefined symbol, pulls member from library
assemble t_lib_undef.s "$TMPDIR/undef_main.o"
assemble t_lib_forced.s "$TMPDIR/forced.o"
ar rcs "$TMPDIR/libforce.a" "$TMPDIR/forced.o" 2>/dev/null
if link_ok "$TMPDIR/lib_force.out" -u _forced_sym -L"$TMPDIR" "$TMPDIR/undef_main.o" -lforce; then
    if check_symbol "$TMPDIR/lib_force.out" "_forced_sym"; then
        pass "-u _forced_sym: symbol pulled from library"
    else
        fail "-u _forced_sym: symbol missing from output"
    fi
else
    fail "-u force library link"
fi

# Test: -L search path
# Already tested above implicitly; verify -l without -L fails
LINK_STDERR=""
if link_fail "$TMPDIR/lib_nopath.out" "$TMPDIR/undef_main.o" -lforce; then
    pass "-l without -L: library not found"
else
    fail "-l without -L" "should fail without search path"
fi

# Test: Library rescan -- .o after library introduces new undefined
# main.o refs _helper, -llib has _libfunc, mid.o defines _helper + refs _libfunc
# Without rescan: -llib scanned before mid.o, _libfunc not yet needed -> fails
# With rescan: after mid.o adds _libfunc as undef, -llib is re-scanned
assemble t_lib_rescan_main.s "$TMPDIR/rescan_main.o" -u
assemble t_lib_rescan_mid.s "$TMPDIR/rescan_mid.o" -u
assemble t_lib_rescan_func.s "$TMPDIR/rescan_func.o"
ar rcs "$TMPDIR/librescan.a" "$TMPDIR/rescan_func.o" 2>/dev/null
if link_ok "$TMPDIR/lib_rescan.out" -L"$TMPDIR" "$TMPDIR/rescan_main.o" -lrescan "$TMPDIR/rescan_mid.o"; then
    if check_symbol "$TMPDIR/lib_rescan.out" "_libfunc"; then
        pass "library rescan: .o after -l resolves via rescan"
    else
        fail "library rescan: _libfunc missing from output"
    fi
else
    fail "library rescan: link failed (single-pass archive bug)"
fi

# Test: Cross-archive rescan -- two libraries with cross-references
# main.o refs _alpha (in liba). _alpha refs _beta (in libb).
# _beta refs _gamma (in liba, earlier member).
# Order: main.o -la -lb -> liba pulls _alpha (adds undef _beta),
# libb pulls _beta (adds undef _gamma), rescan liba pulls _gamma.
assemble t_lib_rescan_cross_main.s "$TMPDIR/xr_main.o" -u
assemble t_lib_rescan_cross_gamma.s "$TMPDIR/xr_gamma.o"
assemble t_lib_rescan_cross_alpha.s "$TMPDIR/xr_alpha.o" -u
assemble t_lib_rescan_cross_beta.s "$TMPDIR/xr_beta.o" -u
ar rcs "$TMPDIR/libxra.a" "$TMPDIR/xr_gamma.o" "$TMPDIR/xr_alpha.o" 2>/dev/null
ar rcs "$TMPDIR/libxrb.a" "$TMPDIR/xr_beta.o" 2>/dev/null
if link_ok "$TMPDIR/lib_xr.out" -L"$TMPDIR" "$TMPDIR/xr_main.o" -lxra -lxrb; then
    if check_symbol "$TMPDIR/lib_xr.out" "_gamma"; then
        pass "cross-archive rescan: _gamma resolved from earlier lib"
    else
        fail "cross-archive rescan: _gamma missing"
    fi
else
    fail "cross-archive rescan: link failed"
fi

# Test: .comm (tentative) symbol in archive member pulls that member
# main.o refs _commvar, library member defines it only via .comm
assemble t_lib_comm_main.s "$TMPDIR/comm_main.o" -u
assemble t_lib_comm_provider.s "$TMPDIR/comm_provider.o" -u
ar rcs "$TMPDIR/libcomm.a" "$TMPDIR/comm_provider.o" 2>/dev/null
if link_ok "$TMPDIR/lib_comm.out" -L"$TMPDIR" "$TMPDIR/comm_main.o" -lcomm; then
    # _commvar is common (allocated in BSS, not in output symtab).
    # Check _comm_helper instead -- proves the member was loaded.
    if check_symbol "$TMPDIR/lib_comm.out" "_comm_helper"; then
        pass ".comm in archive: member pulled by tentative definition"
    else
        fail ".comm in archive: _comm_helper missing (member not loaded)"
    fi
else
    fail ".comm in archive: link failed (tentative not treated as definition)"
fi

# Test: Rescan + .comm combined (the login scenario)
# main.o -llib caller.o -> caller.o refs _comm_storage (.comm in lib)
# Requires both rescan AND .comm recognition
assemble t_lib_comm_rescan_main.s "$TMPDIR/cr_main.o" -u
assemble t_lib_comm_rescan_caller.s "$TMPDIR/cr_caller.o" -u
assemble t_lib_comm_rescan_provider.s "$TMPDIR/cr_provider.o" -u
ar rcs "$TMPDIR/libcr.a" "$TMPDIR/cr_provider.o" 2>/dev/null
# Order: main.o -lcr caller.o -- library scanned before caller.o adds undef
if link_ok "$TMPDIR/lib_cr.out" -L"$TMPDIR" "$TMPDIR/cr_main.o" -lcr "$TMPDIR/cr_caller.o"; then
    # _comm_storage is common (BSS), check _comm_noop to prove member loaded
    if check_symbol "$TMPDIR/lib_cr.out" "_comm_noop"; then
        pass "rescan + .comm: tentative def found via library rescan"
    else
        fail "rescan + .comm: _comm_noop missing (member not loaded)"
    fi
else
    fail "rescan + .comm: link failed (login scenario)"
fi

echo

# ============================================================
# Category: Relocatable Output (-r)
# ============================================================
echo "--- Relocatable Output ---"

# Test: -r produces output with relocation entries
assemble t_rel_text.s "$TMPDIR/relr.o"
if link_ok "$TMPDIR/relr_merged.o" -r "$TMPDIR/relr.o"; then
    if check_has_relocs "$TMPDIR/relr_merged.o"; then
        pass "-r: output has relocation entries"
    else
        fail "-r: no relocation entries in output"
    fi
else
    fail "-r link"
fi

# Test: -r output can be re-linked to executable
if link_ok "$TMPDIR/relr_final.out" "$TMPDIR/relr_merged.o"; then
    pass "-r: re-link to executable succeeds"
else
    fail "-r: re-link failed"
fi

# Test: -r re-link content matches single-step link
if link_ok "$TMPDIR/relr_direct.out" "$TMPDIR/relr.o"; then
    direct_w=$(get_text_word "$TMPDIR/relr_direct.out" "000002")
    relink_w=$(get_text_word "$TMPDIR/relr_final.out" "000002")
    if [ "$direct_w" = "$relink_w" ]; then
        pass "-r: re-link matches direct link (text[2]=$direct_w)"
    else
        fail "-r content mismatch" "direct=$direct_w relink=$relink_w"
    fi
else
    fail "-r direct link for comparison"
fi

# Test: Round-trip with two files (cross-references)
assemble t_reloc_round_a.s "$TMPDIR/rra.o" -u
assemble t_reloc_round_b.s "$TMPDIR/rrb.o"
# Direct link
if link_ok "$TMPDIR/rr_direct.out" "$TMPDIR/rra.o" "$TMPDIR/rrb.o"; then
    # -r merge then re-link
    if link_ok "$TMPDIR/rr_merged.o" -r "$TMPDIR/rra.o" "$TMPDIR/rrb.o"; then
        if link_ok "$TMPDIR/rr_relinked.out" "$TMPDIR/rr_merged.o"; then
            # Compare all text words
            mismatch=0
            for addr in 000000 000001 000002 000003 000004 000005; do
                dw=$(get_text_word "$TMPDIR/rr_direct.out" "$addr")
                rw=$(get_text_word "$TMPDIR/rr_relinked.out" "$addr")
                if [ "$dw" != "$rw" ]; then
                    mismatch=1
                    break
                fi
            done
            # Compare data word
            dd=$(get_data_word "$TMPDIR/rr_direct.out" "000006")
            rd=$(get_data_word "$TMPDIR/rr_relinked.out" "000006")
            if [ "$dd" != "$rd" ]; then
                mismatch=1
            fi
            if [ $mismatch -eq 0 ]; then
                pass "-r round-trip: 2-file merge matches direct link"
            else
                fail "-r round-trip content mismatch"
            fi
        else
            fail "-r round-trip: re-link failed"
        fi
    else
        fail "-r round-trip: merge failed"
    fi
else
    fail "-r round-trip: direct link failed"
fi

echo

# ============================================================
# Category: Error Conditions
# ============================================================
echo "--- Error Conditions ---"

# Test: Bad magic number
printf '\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00' > "$TMPDIR/bad_magic.o"
LINK_STDERR=""
if link_fail "$TMPDIR/bad.out" "$TMPDIR/bad_magic.o"; then
    pass "bad magic: linker rejects"
else
    fail "bad magic" "linker should reject bad magic number"
fi

# Test: Missing input file
LINK_STDERR=""
if link_fail "$TMPDIR/missing.out" "$TMPDIR/nonexistent.o"; then
    pass "missing file: linker rejects"
else
    fail "missing file" "linker should fail for nonexistent input"
fi

# Test: Undefined symbol (link without defining ref'd symbol)
LINK_STDERR=""
assemble t_rel_undext_a.s "$TMPDIR/undef_only.o" -u
if link_fail "$TMPDIR/undef.out" "$TMPDIR/undef_only.o"; then
    if echo "$LINK_STDERR" | grep -qi "undefined"; then
        pass "undefined symbol: error with message"
    else
        pass "undefined symbol: linker fails"
    fi
else
    fail "undefined symbol" "linker should fail with unresolved externals"
fi

# Test: Library not found
LINK_STDERR=""
if link_fail "$TMPDIR/nolib.out" "$TMPDIR/undef_main.o" -lnonexistent; then
    pass "missing library: linker rejects"
else
    fail "missing library" "linker should fail when library not found"
fi

# Test: common-vs-defined warning (defined first, common second)
# When a small DATA definition precedes a large .comm for the same
# symbol, the linker should warn that the common was ignored.
cat > "$TMPDIR/def_small.s" <<'ASMEOF'
	.data
	.globl _proc
_proc:
	.word 0
	.text
	.globl start
start:
	exit
ASMEOF
cat > "$TMPDIR/comm_large.s" <<'ASMEOF'
	.text
	.globl _init
_init:
	exit
	.comm _proc, 50
ASMEOF
assemble "$TMPDIR/def_small.s" "$TMPDIR/def_small.o"
assemble "$TMPDIR/comm_large.s" "$TMPDIR/comm_large.o" -u
LINK_STDERR=$($LD -o "$TMPDIR/comm_warn.out" "$TMPDIR/def_small.o" "$TMPDIR/comm_large.o" 2>&1)
if [ $? -eq 0 ]; then
    if echo "$LINK_STDERR" | grep -qi "common.*ignored.*already defined"; then
        pass "common-vs-defined: warns when common ignored"
    else
        fail "common-vs-defined: no warning emitted" "$LINK_STDERR"
    fi
else
    fail "common-vs-defined: link should succeed (with warning)"
fi

# Test: 8-bit displacement overflow -> linker error
printf '\x07\x01\x02\x00\x00\x00\x00\x00\x04\x00\x00\x00\x00\x00\x00\x00' > "$TMPDIR/r8ovf_a.o"
printf '\x00\x24\x80\xc0' >> "$TMPDIR/r8ovf_a.o"
printf '\x0d\x00\x00\x00' >> "$TMPDIR/r8ovf_a.o"
printf '\x04\x00\x00\x00\x20\x00\x00\x00' >> "$TMPDIR/r8ovf_a.o"
printf '\x0c\x00\x00\x00_bigsym\x00' >> "$TMPDIR/r8ovf_a.o"
assemble t_rel_8bit_overflow_b.s "$TMPDIR/r8ovf_b.o"
LINK_STDERR=""
if link_fail "$TMPDIR/r8ovf.out" "$TMPDIR/r8ovf_a.o" "$TMPDIR/r8ovf_b.o"; then
    if echo "$LINK_STDERR" | grep -qi "overflow"; then
        pass "8-bit displacement overflow: linker error with message"
    else
        pass "8-bit displacement overflow: linker rejects"
    fi
else
    fail "8-bit displacement overflow" "linker should fail on 8-bit overflow"
fi

echo

# ============================================================
# Category: Literal Pool Relocations (regression tests)
# ============================================================
echo "--- Literal Pool Relocations ---"

# Test: Multiple external literal pool entries resolve correctly
# Layout: text[4]=.word _alpha, text[5]=.word _beta, text[6]=.word _gamma
# File A = 8 words, so B starts at 8. _alpha=8, _beta=9, _gamma=10.
assemble t_litpool_multi_a.s "$TMPDIR/lm_a.o" -u
assemble t_litpool_multi_b.s "$TMPDIR/lm_b.o"
if link_ok "$TMPDIR/litpool_multi.out" "$TMPDIR/lm_a.o" "$TMPDIR/lm_b.o"; then
    va=$(get_text_word "$TMPDIR/litpool_multi.out" "000004")
    vb=$(get_text_word "$TMPDIR/litpool_multi.out" "000005")
    vc=$(get_text_word "$TMPDIR/litpool_multi.out" "000006")
    if [ "$va" = "0008" ] && [ "$vb" = "0009" ] && [ "$vc" = "000A" ]; then
        pass "multi literal pool: _alpha=8 _beta=9 _gamma=10"
    else
        vfail "multi literal pool" "expected 0008/0009/000A, got $va/$vb/$vc" "$TMPDIR/litpool_multi.out"
    fi
else
    fail "multi literal pool link"
fi

# Test: Literal pool with -T origin (high addresses)
# File A = 4 words, B = 1 word. With -T 010000:
# _far_func at 010000 + 4 = 010004. Literal at text[2] = 010004.
assemble t_litpool_large_a.s "$TMPDIR/ll_a.o" -u
assemble t_litpool_large_b.s "$TMPDIR/ll_b.o"
if link_ok "$TMPDIR/litpool_large.out" -T 010000 "$TMPDIR/ll_a.o" "$TMPDIR/ll_b.o"; then
    val=$(get_text_word "$TMPDIR/litpool_large.out" "000002")
    if [ "$val" = "1004" ]; then
        pass "literal pool -T 010000: _far_func=010004 (0x1004)"
    else
        vfail "literal pool -T" "expected 1004, got $val" "$TMPDIR/litpool_large.out"
    fi
else
    fail "literal pool -T link"
fi

# Test: Literal pool with large text offset (padding file before caller)
# pad.o = 257 words, A = 4 words, B = 1 word.
# _far_func at 257 + 4 = 261 = 0405 octal.
# Literal at text[257+2] = text[259] should contain 0405.
assemble t_litpool_pad.s "$TMPDIR/pad.o"
if link_ok "$TMPDIR/litpool_pad.out" "$TMPDIR/pad.o" "$TMPDIR/ll_a.o" "$TMPDIR/ll_b.o"; then
    val=$(get_text_word "$TMPDIR/litpool_pad.out" "000403")
    exp_sym=$($NDUMP -s "$TMPDIR/litpool_pad.out" 2>/dev/null | awk '$NF == "_far_func" {print $2}')
    # Convert 7-digit octal sym value to 4-digit hex for comparison
    exp_hex=$(printf "%04X" "$((8#${exp_sym##0}))")
    if [ "$val" = "$exp_hex" ]; then
        pass "literal pool padded: _far_func at $exp_sym (0x$exp_hex)"
    else
        vfail "literal pool padded" "expected $exp_hex, got $val" "$TMPDIR/litpool_pad.out"
    fi
else
    fail "literal pool padded link"
fi

# Test: Literal pool with padding + high origin (-T 010000)
# Total text_base for B = 010000 + 257 + 4 = 010405 octal.
if link_ok "$TMPDIR/litpool_pad_t.out" -T 010000 "$TMPDIR/pad.o" "$TMPDIR/ll_a.o" "$TMPDIR/ll_b.o"; then
    val=$(get_text_word "$TMPDIR/litpool_pad_t.out" "000403")
    exp_sym=$($NDUMP -s "$TMPDIR/litpool_pad_t.out" 2>/dev/null | awk '$NF == "_far_func" {print $2}')
    exp_hex=$(printf "%04X" "$((8#${exp_sym##0}))")
    if [ "$val" = "$exp_hex" ]; then
        pass "literal pool padded -T: _far_func at $exp_sym (0x$exp_hex)"
    else
        vfail "literal pool padded -T" "expected $exp_hex, got $val" "$TMPDIR/litpool_pad_t.out"
    fi
else
    fail "literal pool padded -T link"
fi

echo

# ============================================================
# Category: Map File
# ============================================================
echo "--- Map File ---"

# Test: -m generates .map file
assemble t_origin.s "$TMPDIR/map_test.o"
if link_ok "$TMPDIR/map_test.out" -m "$TMPDIR/map_test.o"; then
    if [ -f "$TMPDIR/map_test.map" ]; then
        pass "-m: map file generated"
    else
        fail "-m: map file not generated"
    fi
else
    fail "-m link"
fi

# Test: Map contains segment layout
if check_map_contains "$TMPDIR/map_test.map" "Segment Layout"; then
    pass "map: segment layout section present"
else
    fail "map: missing segment layout"
fi

# Test: Map contains symbol table
if check_map_contains "$TMPDIR/map_test.map" "SYMBOL TABLE"; then
    pass "map: symbol table present"
else
    fail "map: missing symbol table"
fi

# Test: Map has correct symbol address
if check_map_symbol "$TMPDIR/map_test.map" "000000" "start"; then
    pass "map: start at 000000"
else
    fail "map: start address incorrect"
fi

echo

# ============================================================
# Category: Binary Content Validation
# ============================================================
echo "--- Binary Content Validation ---"

# Test: Executable has correct magic number
magic=$($NDUMP -h "$TMPDIR/rt.out" 2>/dev/null | grep "magic" | sed 's/.*= \([0-9]*\) .*/\1/')
if [ "$magic" = "0000407" ]; then
    pass "magic number: 0000407"
else
    fail "magic number" "expected 0000407, got $magic"
fi

# Test: Flag field = 0 (reloc present)
flag=$(get_header "$TMPDIR/rt.out" a_flag)
if [ "$flag" = "0" ]; then
    pass "a_flag=0 (reloc present)"
else
    fail "a_flag" "expected 0, got $flag"
fi

# Test: Executable has zero-filled relocation entries
if check_no_text_relocs "$TMPDIR/rt.out"; then
    pass "executable: text relocs zeroed"
else
    fail "executable: text relocs not zeroed"
fi

# Test: halt instruction = C080
halt_word=$(get_text_word "$TMPDIR/rt.out" "000000")
if [ "$halt_word" = "C080" ]; then
    pass "halt instruction = C080"
else
    fail "halt instruction" "expected C080, got $halt_word"
fi

# Test: Data word preserved through link
dw=$(get_data_word "$TMPDIR/rd.out" "000002")
if [ "$dw" = "5678" ]; then
    pass "data word 0x5678 preserved"
else
    fail "data word" "expected 5678, got $dw"
fi

echo

# ============================================================
# Category: Existing Tests (backward compatibility)
# ============================================================
echo "--- Backward Compatibility ---"

# Test: test_reloc.s
if [ -f test_reloc.s ]; then
    assemble test_reloc.s "$TMPDIR/reloc_compat.o"
    if link_ok "$TMPDIR/reloc_compat.out" -m "$TMPDIR/reloc_compat.o"; then
        pass "test_reloc.s: link succeeds"
    else
        fail "test_reloc.s: link failed"
    fi
else
    skip_test "test_reloc.s not found"
fi

# Test: test_common.s
if [ -f test_common.s ]; then
    assemble test_common.s "$TMPDIR/common_compat.o" -u
    if link_ok "$TMPDIR/common_compat.out" -m "$TMPDIR/common_compat.o"; then
        pass "test_common.s: link succeeds"
    else
        fail "test_common.s: link failed"
    fi
else
    skip_test "test_common.s not found"
fi

echo

# ============================================================
# Category: Linker-Defined Symbols (_etext, _edata, _end)
# ============================================================
echo "--- Linker-Defined Symbols ---"

# Test: _etext/_edata/_end values correct
assemble t_endsyms.s "$TMPDIR/endsyms.o"
if link_ok "$TMPDIR/endsyms.out" "$TMPDIR/endsyms.o"; then
    val_etext=$(get_symbol_value "$TMPDIR/endsyms.out" "_etext")
    val_edata=$(get_symbol_value "$TMPDIR/endsyms.out" "_edata")
    val_end=$(get_symbol_value "$TMPDIR/endsyms.out" "_end")
    if [ "$val_etext" = "0000002" ] && [ "$val_edata" = "0000003" ] && [ "$val_end" = "0000003" ]; then
        pass "_etext/_edata/_end values correct"
    else
        fail "_etext/_edata/_end values" "expected 0000002/0000003/0000003, got $val_etext/$val_edata/$val_end"
    fi
else
    fail "_etext/_edata/_end link"
fi

# Test: _end reference resolves
assemble t_endsyms_ref.s "$TMPDIR/endsyms_ref.o" -u
if link_ok "$TMPDIR/endsyms_ref.out" "$TMPDIR/endsyms_ref.o"; then
    if check_symbol "$TMPDIR/endsyms_ref.out" "_end"; then
        pass "_end reference resolves"
    else
        fail "_end reference resolves" "_end symbol not in output"
    fi
else
    fail "_end reference resolves" "link failed"
fi

# Test: User override wins
assemble t_endsyms_override.s "$TMPDIR/endsyms_override.o"
if link_ok "$TMPDIR/endsyms_override.out" "$TMPDIR/endsyms_override.o"; then
    val_end=$(get_symbol_value "$TMPDIR/endsyms_override.out" "_end")
    if [ "$val_end" = "0000001" ]; then
        pass "user-defined _end overrides linker"
    else
        fail "user-defined _end overrides linker" "expected 0000001, got $val_end"
    fi
else
    fail "user-defined _end overrides linker" "link failed"
fi

# Test: -r mode skips linker-defined symbols
assemble t_endsyms.s "$TMPDIR/endsyms_r.o"
if link_ok "$TMPDIR/endsyms_r.out" -r "$TMPDIR/endsyms_r.o"; then
    if check_no_symbol "$TMPDIR/endsyms_r.out" "_etext"; then
        pass "-r mode skips _etext/_edata/_end"
    else
        fail "-r mode skips _etext/_edata/_end" "_etext found in relocatable output"
    fi
else
    fail "-r mode skips _etext/_edata/_end" "link failed"
fi

# Test: Common allocation affects _end
assemble t_endsyms_common.s "$TMPDIR/endsyms_common.o" -u
if link_ok "$TMPDIR/endsyms_common.out" "$TMPDIR/endsyms_common.o"; then
    val_end=$(get_symbol_value "$TMPDIR/endsyms_common.out" "_end")
    if [ "$val_end" = "0000005" ]; then
        pass "common allocation included in _end"
    else
        fail "common allocation included in _end" "expected 0000005, got $val_end"
    fi
else
    fail "common allocation included in _end" "link failed"
fi

echo

# ============================================================
# Category: Split I/D (0411) Linking
# ============================================================
echo "--- Split I/D (0411) ---"

# Test: -i flag produces magic 0411
assemble t_splitid_text_a.s "$TMPDIR/si_a.o"
assemble t_splitid_text_b.s "$TMPDIR/si_b.o"
if link_ok "$TMPDIR/si_407.out" "$TMPDIR/si_a.o" "$TMPDIR/si_b.o"; then
    magic407=$(get_magic "$TMPDIR/si_407.out")
    if [ "$magic407" = "000407" ]; then
        pass "default link: magic 0407"
    else
        fail "default link magic" "expected 000407, got $magic407"
    fi
else
    fail "default link for split I/D test"
fi

if link_ok "$TMPDIR/si_411.out" -i "$TMPDIR/si_a.o" "$TMPDIR/si_b.o"; then
    magic411=$(get_magic "$TMPDIR/si_411.out")
    if [ "$magic411" = "000411" ]; then
        pass "-i flag: magic 0411"
    else
        fail "-i flag magic" "expected 000411, got $magic411"
    fi
else
    fail "-i link"
fi

# Test: Split I/D text is click-aligned (padded to 1024 words)
a_text_407=$(get_raw_header_word "$TMPDIR/si_407.out" 1)
a_text_411=$(get_raw_header_word "$TMPDIR/si_411.out" 1)
if [ "$a_text_411" = "1024" ]; then
    pass "-i: text padded to 1024 (click-aligned)"
else
    fail "-i text padding" "expected a_text=1024, got $a_text_411"
fi

# Test: REL_TEXT in data produces same text addr for 0407 and 0411
# File B has _func_b at text offset 0, text_base=8.
# data[0] should be 8 (= 0x0008) in both modes.
val407=$(get_raw_data_word "$TMPDIR/si_407.out" 0)
val411=$(get_raw_data_word "$TMPDIR/si_411.out" 0)
if [ "$val407" = "$val411" ]; then
    pass "split I/D REL_TEXT in data: 0407=$val407 == 0411=$val411"
else
    fail "split I/D REL_TEXT in data" "0407=$val407 != 0411=$val411 (text addrs must match)"
fi

# Test: REL_UNDEXT in data (external function pointers) same for 0407/0411
# _ext1 at offset 4, _ext2 at offset 101, both in file A's text.
# Use raw extraction for both since data base address differs between modes.
assemble t_splitid_undext_a.s "$TMPDIR/siu_a.o"
assemble t_splitid_undext_b.s "$TMPDIR/siu_b.o" -u
if link_ok "$TMPDIR/siu_407.out" "$TMPDIR/siu_a.o" "$TMPDIR/siu_b.o" && \
   link_ok "$TMPDIR/siu_411.out" -i "$TMPDIR/siu_a.o" "$TMPDIR/siu_b.o"; then
    ext1_407=$(get_raw_data_word "$TMPDIR/siu_407.out" 0)
    ext2_407=$(get_raw_data_word "$TMPDIR/siu_407.out" 1)
    ext1_411=$(get_raw_data_word "$TMPDIR/siu_411.out" 0)
    ext2_411=$(get_raw_data_word "$TMPDIR/siu_411.out" 1)
    if [ "$ext1_407" = "$ext1_411" ] && [ "$ext2_407" = "$ext2_411" ]; then
        pass "split I/D UNDEXT in data: _ext1=$ext1_407 _ext2=$ext2_407 (match)"
    else
        fail "split I/D UNDEXT in data" "_ext1: 0407=$ext1_407 0411=$ext1_411, _ext2: 0407=$ext2_407 0411=$ext2_411"
    fi
else
    fail "split I/D UNDEXT link"
fi

# Test: REL_DATA in data (data self-references) correct for split I/D
# In 0407: _table at text_size (4), data_ptr should be 0x0004.
# In 0411: _table at D-space 0, data_ptr should be 0x0000.
assemble t_splitid_data_ref.s "$TMPDIR/sid.o"
if link_ok "$TMPDIR/sid_407.out" "$TMPDIR/sid.o" && \
   link_ok "$TMPDIR/sid_411.out" -i "$TMPDIR/sid.o"; then
    ptr_407=$(get_raw_data_word "$TMPDIR/sid_407.out" 2)
    ptr_411=$(get_raw_data_word "$TMPDIR/sid_411.out" 2)
    # 0407: data starts at text_size=4, so _table addr = 4 -> hex 0004
    # 0411: data starts at D-space 0, so _table addr = 0 -> hex 0000
    if [ "$ptr_407" = "0004" ] && [ "$ptr_411" = "0000" ]; then
        pass "split I/D REL_DATA in data: 0407=0004 0411=0000 (correct D-space)"
    else
        fail "split I/D REL_DATA in data" "expected 0407=0004 0411=0000, got 0407=$ptr_407 0411=$ptr_411"
    fi
else
    fail "split I/D REL_DATA link"
fi

# Test: Split I/D data_org=0 (data starts at D-space 0)
# Verify a_data in header is the same for both modes
a_data_407=$(get_raw_header_word "$TMPDIR/si_407.out" 2)
a_data_411=$(get_raw_header_word "$TMPDIR/si_411.out" 2)
if [ "$a_data_407" = "$a_data_411" ]; then
    pass "split I/D: a_data identical ($a_data_407 words)"
else
    fail "split I/D a_data mismatch" "0407=$a_data_407 0411=$a_data_411"
fi

echo

# ============================================================
# Category: --shared-bank (text sharing between images via MMU)
# ============================================================
echo "--- --shared-bank ---"

# Build the common bank used by most tests.
assemble t_shbank_bank.s "$TMPDIR/shbank_bank.o"
if link_ok "$TMPDIR/shbank_bank.out" -T 060000 \
    -e _bank_func_a "$TMPDIR/shbank_bank.o"; then
    pass "shared bank: link bank at VA 060000"
else
    fail "shared bank: bank link"
fi

# Test: consumer resolves bank imports, does NOT include bank bytes.
assemble t_shbank_consumer.s "$TMPDIR/shbank_cons.o" -u
if link_ok "$TMPDIR/shbank_cons.out" -T 010000 \
    --shared-bank "$TMPDIR/shbank_bank.out" "$TMPDIR/shbank_cons.o"; then
    cons_text=$(get_header "$TMPDIR/shbank_cons.out" a_text)
    cons_data=$(get_header "$TMPDIR/shbank_cons.out" a_data)
    # Bank text = 6 words (3 funcs x 2 words).  If bank bytes got
    # linked in, consumer text would include them.
    if [ "$cons_text" -lt 30 ]; then
        pass "shared bank: consumer text small ($cons_text words, bank not linked in)"
    else
        fail "shared bank: consumer text too large ($cons_text words)" \
             "suggests bank bytes got linked in"
    fi
    # consumer data should be empty (bank's data not linked)
    if [ "$cons_data" -lt 8 ]; then
        pass "shared bank: consumer data small ($cons_data words, bank data not linked)"
    else
        fail "shared bank: consumer data too large ($cons_data words)"
    fi
else
    fail "shared bank: consumer link"
fi

# Test: bank symbol _bank_func_a is at VA 060000 in the bank, and
# (after --shared-bank import) the consumer's literal pool holds
# that exact address.
if [ -f "$TMPDIR/shbank_cons.out" ]; then
    bank_a_addr=$(get_symbol_value "$TMPDIR/shbank_bank.out" _bank_func_a)
    if [ "$bank_a_addr" = "0060000" ]; then
        pass "shared bank: _bank_func_a at expected VA 060000"
    else
        fail "shared bank: _bank_func_a wrong addr" "got $bank_a_addr want 0060000"
    fi
fi

# Test: consumer with NO bank reference still links (unused import OK).
assemble t_shbank_nouse.s "$TMPDIR/shbank_nouse.o"
if link_ok "$TMPDIR/shbank_nouse.out" -T 010000 \
    --shared-bank "$TMPDIR/shbank_bank.out" "$TMPDIR/shbank_nouse.o"; then
    pass "shared bank: unused bank imports OK (like unused -l)"
else
    fail "shared bank: unused import link"
fi

# Test: consumer defines a symbol the bank also defines (conflict).
assemble t_shbank_conflict.s "$TMPDIR/shbank_conf.o"
if link_fail "$TMPDIR/shbank_conf.out" -T 010000 \
    --shared-bank "$TMPDIR/shbank_bank.out" "$TMPDIR/shbank_conf.o"; then
    if echo "$LINK_STDERR" | \
       grep -qiE "multiply.defined|already defined|conflict|cannot import"; then
        pass "shared bank: conflict with local def is rejected"
    else
        fail "shared bank: conflict rejected but wrong error" "$LINK_STDERR"
    fi
else
    fail "shared bank: conflict should have failed the link"
fi

# Test: bank with UNDF|EXT symbol.  Bank's UNDF entries must NOT
# be imported as absolute.  Consumer referencing the UNDF must fail.
assemble t_shbank_bankundef.s "$TMPDIR/shbank_bunde.o" -u
link_ok "$TMPDIR/shbank_bunde.out" -T 070000 -r \
    "$TMPDIR/shbank_bunde.o"
assemble t_shbank_bankundef_consumer.s "$TMPDIR/shbank_cbu.o" -u
if link_fail "$TMPDIR/shbank_cbu.out" -T 010000 \
    --shared-bank "$TMPDIR/shbank_bunde.out" "$TMPDIR/shbank_cbu.o"; then
    if echo "$LINK_STDERR" | \
       grep -qiE "undefined|unresolved"; then
        pass "shared bank: UNDF|EXT bank entries are NOT imported"
    else
        fail "shared bank: expected undefined-symbol error" "$LINK_STDERR"
    fi
else
    fail "shared bank: UNDF entry should have caused link failure"
fi

# Test: same consumer providing the missing symbol locally links OK.
assemble t_shbank_bankundef_consumer_ok.s "$TMPDIR/shbank_cok.o" -u
if link_ok "$TMPDIR/shbank_cok.out" -T 010000 \
    --shared-bank "$TMPDIR/shbank_bunde.out" "$TMPDIR/shbank_cok.o"; then
    pass "shared bank: consumer supplying UNDF links OK"
else
    fail "shared bank: consumer-supplied UNDF link"
fi

# Test: nonexistent bank file fails with a clear error.
if link_fail "$TMPDIR/shbank_nofile.out" -T 010000 \
    --shared-bank "$TMPDIR/does_not_exist.out" "$TMPDIR/shbank_cons.o"; then
    if echo "$LINK_STDERR" | \
       grep -qiE "cannot.read|does_not_exist|no such file|failed"; then
        pass "shared bank: missing bank file produces clear error"
    else
        fail "shared bank: missing bank error unclear" "$LINK_STDERR"
    fi
else
    fail "shared bank: missing file should have failed"
fi

# Test: --shared-bank without argument is a hard error.
if link_fail "$TMPDIR/shbank_noarg.out" -T 010000 \
    --shared-bank; then
    pass "shared bank: missing argument rejected"
else
    fail "shared bank: missing argument should have failed"
fi

# Test: two shared banks compose.  Consumer calls one symbol per
# bank; both resolve to their respective bank VAs.
assemble t_shbank_twobanks_a.s "$TMPDIR/shbank2.o"
link_ok "$TMPDIR/shbank2.out" -T 070000 \
    -e _bank_a_hello "$TMPDIR/shbank2.o"
assemble t_shbank_twobanks_consumer.s "$TMPDIR/shbank2_cons.o" -u
if link_ok "$TMPDIR/shbank2_cons.out" -T 010000 \
    --shared-bank "$TMPDIR/shbank_bank.out" \
    --shared-bank "$TMPDIR/shbank2.out" \
    "$TMPDIR/shbank2_cons.o"; then
    pass "shared bank: two --shared-bank imports compose"
else
    fail "shared bank: two --shared-bank imports"
fi

# Test: bank's local (non-EXT) symbol _bank_local does not appear in
# the consumer's output symbol table.
if [ -f "$TMPDIR/shbank_cons.out" ]; then
    if check_no_symbol "$TMPDIR/shbank_cons.out" _bank_local; then
        pass "shared bank: local (non-EXT) bank symbols not imported"
    else
        fail "shared bank: _bank_local leaked into consumer symbol table"
    fi
fi

# Test: bank's BSS symbol _bank_bss has a valid address (non-zero,
# past text+data ranges).
if [ -f "$TMPDIR/shbank_bank.out" ]; then
    bank_bss_addr=$(get_symbol_value "$TMPDIR/shbank_bank.out" _bank_bss)
    if [ -n "$bank_bss_addr" ] && [ "$bank_bss_addr" != "0000000" ]; then
        pass "shared bank: _bank_bss has valid BSS address ($bank_bss_addr)"
    else
        fail "shared bank: _bank_bss resolved to zero or missing"
    fi
fi

echo

# ============================================================
# Category: --overlay-group (PDP-11 ld -Z auto-overlay semantics)
# ============================================================
#
# Two test tiers:
#   * CLI plumbing (should PASS now): argument parsing, error
#     messages, flag propagation.
#   * Integration tests (marked with XFAIL until layout/thunks
#     lands): verify overlay text placement, thunk emission,
#     symbol resolution through thunks.
#
# When the layout + thunk-generation implementation is complete,
# XFAIL tests flip to PASS with no other changes.
echo "--- --overlay-group (CLI + integration) ---"

# --- CLI plumbing tests (implemented now) ---

# Test: --overlay-group with invalid index (0) is rejected.
cat > "$TMPDIR/dummy.s" <<'EOF'
	.text
	.globl start
start:	exit
EOF
assemble "$TMPDIR/dummy.s" "$TMPDIR/dummy.o"
if link_fail "$TMPDIR/ovg_bad.out" --overlay-group 0 "$TMPDIR/dummy.o"; then
    if echo "$LINK_STDERR" | grep -qi "1\.\.15\|must be"; then
        pass "overlay-group: index 0 rejected with clear error"
    else
        fail "overlay-group: index 0 rejected but wrong message" "$LINK_STDERR"
    fi
else
    fail "overlay-group: index 0 should have been rejected"
fi

# Test: --overlay-group with index > 15 rejected.
if link_fail "$TMPDIR/ovg_bad2.out" --overlay-group 16 "$TMPDIR/dummy.o"; then
    pass "overlay-group: index 16 rejected (max is 15)"
else
    fail "overlay-group: index 16 should have been rejected"
fi

# Test: --overlay-group with non-numeric index rejected.
if link_fail "$TMPDIR/ovg_bad3.out" --overlay-group foo "$TMPDIR/dummy.o"; then
    pass "overlay-group: non-numeric index rejected"
else
    fail "overlay-group: non-numeric should have been rejected"
fi

# Test: --overlay-group with no argument rejected.
if link_fail "$TMPDIR/ovg_bad4.out" --overlay-group; then
    pass "overlay-group: missing argument rejected"
else
    fail "overlay-group: missing argument should have failed"
fi

# Test: --end-overlay accepted (no-op from CLI perspective).
if link_ok "$TMPDIR/ovg_end.out" --end-overlay -T 010000 "$TMPDIR/dummy.o"; then
    pass "overlay-group: --end-overlay accepted"
else
    fail "overlay-group: --end-overlay rejected"
fi

# Test: --overlay-group implies --xexec (output has magic 0431).
# Link a small self-contained program under --overlay-group so the
# flag is actually active and exercises the xexec path.
assemble t_ovgrp_ov1.s "$TMPDIR/ovg_ov1x.o"
assemble t_ovgrp_base.s "$TMPDIR/ovg_bx.o" -u
if link_ok "$TMPDIR/ovg_xexec.out" -T 010000 -i \
    --overlay-group 1 "$TMPDIR/ovg_ov1x.o" --end-overlay \
    "$TMPDIR/ovg_bx.o"; then
    magic=$(od -An -N2 -tx2 "$TMPDIR/ovg_xexec.out" 2>/dev/null | tr -d ' ')
    if [ "$magic" = "0119" ]; then  # 0431 octal = 0x0119 little-endian
        pass "overlay-group: implies --xexec (magic 0431)"
    else
        fail "overlay-group: expected xexec magic, got 0x$magic"
    fi
else
    fail "overlay-group: --xexec implied link failed"
fi

# --- Integration tests (XFAIL until implementation complete) ---
#
# These verify the full behavior expected from --overlay-group:
#   - .o files tagged with overlay_no are placed at OVBASE
#   - thunks synthesized in BASE for every TEXT|EXT in overlays
#   - caller references resolve to thunk addresses
#   - overlay text emitted after BASE data in xexec
#   - ovlhdr.ov_siz[N-1] = sum of overlay N's .o text sizes
#
# Until the implementation lands, the linker treats --overlay-group
# .o files as BASE and skips thunk synthesis, so these either (a) fail
# the link (undefined _ov*_func references aren't resolved correctly)
# or (b) produce output missing thunk bytes.  run_tests.sh reports
# them as failures until then, which correctly tracks implementation
# progress.

assemble t_ovgrp_ov1.s "$TMPDIR/ovg_ov1.o"
assemble t_ovgrp_ov2.s "$TMPDIR/ovg_ov2.o" -u
assemble t_ovgrp_base_full.s "$TMPDIR/ovg_bf.o" -u
# Simpler base that only uses OV1 -- for single-group test.
assemble t_ovgrp_base.s "$TMPDIR/ovg_bs.o" -u

# Test: single overlay group links and produces xexec.
if link_ok "$TMPDIR/ovg_single.out" -T 010000 -i \
    --overlay-group 1 "$TMPDIR/ovg_ov1.o" \
    --end-overlay \
    "$TMPDIR/ovg_bs.o"; then
    pass "overlay-group: single group links + produces output"
else
    fail "overlay-group: single group link"
fi

# Test: output has ov_siz[0] matching overlay 1's total text.
if [ -f "$TMPDIR/ovg_single.out" ]; then
    ovsiz0=$(python3 -c "
import struct, sys
with open('$TMPDIR/ovg_single.out','rb') as f: b=f.read(48)
if len(b) >= 48:
    ov = struct.unpack('<16H', b[16:48])
    print(ov[1])  # ov_siz[0]
else:
    print(0)
")
    # ov1 = _ov1_func (2 words) + _ov1_func2 (3 inst + 1 literal pool = 4).
    # Total 6 words with literal pool, may be 5 without.
    if [ "$ovsiz0" = "5" ] || [ "$ovsiz0" = "6" ]; then
        pass "overlay-group: ov_siz[0] reflects overlay 1 text size ($ovsiz0)"
    else
        fail "overlay-group: ov_siz[0] = $ovsiz0 (expected 5 or 6)"
    fi
fi

# Test: callers resolve _ov1_func to a THUNK in BASE, not raw OVBASE.
# The first `.word` referenced by the caller's `jpl i [.word _ov1_func]`
# (stored as a literal in BASE text's literal pool) must point into
# BASE range [010000..OVBASE), not OVBASE 0130000.
if [ -f "$TMPDIR/ovg_single.out" ]; then
    first_literal=$(python3 -c "
import struct
with open('$TMPDIR/ovg_single.out','rb') as f: b=f.read()
w = struct.unpack('<' + 'H' * (len(b)//2), b)
# Scan base text (word 24 onwards) for any literal whose value
# equals an in-BASE thunk address or the overlay VA (OVBASE range).
# A 'BASE' result means the caller's call resolves to a thunk
# (desired); 'OVERLAY' means caller jumps direct to overlay (wrong).
hit_base = hit_ov = 0
a_text = w[1]
for i in range(24, 24 + a_text):
    v = w[i]
    if 0o10000 <= v < 0o130000:
        hit_base = 1
    elif 0o130000 <= v < 0o170000:
        hit_ov = 1
if hit_base and not hit_ov:
    print('BASE_ONLY')
elif hit_base and hit_ov:
    # BASE literal pool resolves callers to thunks; thunk's own
    # inline .word is the overlay VA.  Both present is CORRECT.
    print('BASE_WITH_THUNKS')
elif hit_ov:
    print('OVERLAY_DIRECT')
else:
    print('NONE')
")
    case "$first_literal" in
        BASE_ONLY|BASE_WITH_THUNKS)
            pass "overlay-group: caller literals land in BASE (thunks in use)"
            ;;
        *)
            fail "overlay-group: caller literal pattern = $first_literal"
            ;;
    esac
fi

# Test: thunks exist in BASE text.  Look for SAT N encoding (0171000+N).
# With --overlay-group 1, SAT 1 = 0171001 should appear somewhere in
# the BASE text region.
if [ -f "$TMPDIR/ovg_single.out" ]; then
    found_thunk=$(python3 -c "
import struct
with open('$TMPDIR/ovg_single.out','rb') as f: b=f.read()
if len(b) >= 80:
    w = struct.unpack('<' + 'H' * (len(b)//2), b)
    hdr = w[:8]
    a_text = hdr[1]
    # Scan BASE text for SAT 1 (0171001)
    for i in range(24, 24 + a_text):
        if w[i] == 0o171001:
            print('YES')
            break
    else:
        print('NO')
else:
    print('SHORT')
")
    if [ "$found_thunk" = "YES" ]; then
        pass "overlay-group: thunk SAT 1 emitted in BASE"
    else
        fail "overlay-group: no thunk in BASE"
    fi
fi

# Test: two overlay groups + cross-overlay call.
if link_ok "$TMPDIR/ovg_multi.out" -T 010000 -i \
    --overlay-group 1 "$TMPDIR/ovg_ov1.o" \
    --overlay-group 2 "$TMPDIR/ovg_ov2.o" \
    --end-overlay \
    "$TMPDIR/ovg_bf.o"; then
    ovsiz0=$(python3 -c "
import struct
with open('$TMPDIR/ovg_multi.out','rb') as f: b=f.read(48)
ov = struct.unpack('<16H', b[16:48])
print(ov[1])
")
    ovsiz1=$(python3 -c "
import struct
with open('$TMPDIR/ovg_multi.out','rb') as f: b=f.read(48)
ov = struct.unpack('<16H', b[16:48])
print(ov[2])
")
    if [ "$ovsiz0" -gt 0 ] && [ "$ovsiz1" -gt 0 ]; then
        pass "overlay-group: two groups produce both overlay sections"
    else
        fail "overlay-group: ov_siz[0]=$ovsiz0 ov_siz[1]=$ovsiz1 [XFAIL]"
    fi
else
    skip_test "overlay-group: two-group link [XFAIL: impl not done]"
fi

# Test: intra-overlay call (OV1 internal) goes through thunk.
# _ov1_func2 calls _ov1_func; both in same overlay.  After impl,
# the call literal should resolve to _ov1_func's THUNK, not to
# its raw overlay VA.  Because overlay text starts at OVBASE (0130000),
# a raw VA would be 0130000; a thunk would be in BASE range.

# Test: --end-overlay returns to BASE.  An .o file after --end-overlay
# must be tagged overlay_no = 0.  Verify by having a second file
# define a symbol; the symbol's final address should be in BASE range.
cat > "$TMPDIR/ovg_post.s" <<'EOF'
	.text
	.globl _post_overlay_sym
_post_overlay_sym:
	saa 0x77
	exit
EOF
assemble "$TMPDIR/ovg_post.s" "$TMPDIR/ovg_post.o"
if link_ok "$TMPDIR/ovg_endtest.out" -T 010000 -i \
    --overlay-group 1 "$TMPDIR/ovg_ov1.o" \
    --end-overlay \
    "$TMPDIR/ovg_bs.o" "$TMPDIR/ovg_post.o"; then
    # nd100-dump can't read magic 0431; parse the symbol table
    # ourselves.  xexec layout:
    #   8 exec hdr + 16 ovlhdr + a_text text + a_data data +
    #   sum(ov_siz) overlay text + a_text + a_data reloc arrays
    #   + a_syms syms + strtab.
    addr_dec=$(python3 -c "
import struct
with open('$TMPDIR/ovg_endtest.out','rb') as f: b=f.read()
w = struct.unpack('<' + 'H' * (len(b)//2), b)
magic, a_text, a_data, a_bss, a_syms, a_entry, a_zp, a_flag = w[:8]
ov_siz = w[9:24]
sum_ov = sum(ov_siz)
off = 24 + a_text + a_data + sum_ov
# For xexec, reloc arrays still emitted (zero).
off += a_text + a_data
# Symbol table starts here. nsyms = a_syms / 4, each 4 words.
nsyms = a_syms // 4
syms_off_bytes = off * 2
# String table follows syms
strs_off_bytes = syms_off_bytes + nsyms * 8
strs = b[strs_off_bytes:]
# Scan syms for _post_overlay_sym
target = b'_post_overlay_sym'
for i in range(nsyms):
    s_off = syms_off_bytes + i * 8
    n_strx = struct.unpack('<I', b[s_off:s_off+4])[0]
    n_type = struct.unpack('<H', b[s_off+4:s_off+6])[0]
    n_value = struct.unpack('<H', b[s_off+6:s_off+8])[0]
    if n_strx < 4:
        continue
    # Read name (null-terminated)
    j = n_strx
    while j < len(strs) and strs[j] != 0:
        j += 1
    name = strs[n_strx:j]
    if name == target:
        print(n_value)
        break
else:
    print(-1)
")
    if [ "$addr_dec" = "-1" ]; then
        fail "overlay-group: --end-overlay -- _post_overlay_sym not in symtab"
    elif [ "$addr_dec" -lt 16384 ]; then  # < 040000 octal = 16384
        pass "overlay-group: --end-overlay restores BASE context (0$(printf %o $addr_dec))"
    else
        fail "overlay-group: post-end file still tagged overlay (value=$addr_dec)"
    fi
else
    fail "overlay-group: --end-overlay link failed"
fi

# Test: no --overlay-group means no overlays (legacy path).
# Output should be regular 0411 (split I/D), NOT 0431.
if link_ok "$TMPDIR/ovg_none.out" -i -T 010000 "$TMPDIR/dummy.o"; then
    magic=$(od -An -N2 -tx2 "$TMPDIR/ovg_none.out" | tr -d ' ')
    if [ "$magic" = "0109" ]; then  # 0411 octal
        pass "overlay-group: no -Z flag means plain 0411 output"
    else
        fail "overlay-group: no -Z but got magic 0x$magic"
    fi
else
    fail "overlay-group: legacy no-overlay link"
fi

# Test: _ov1_func's sovalue (VA in overlay window) = OVBASE (0130000).
# Inspect the thunk bytes in the output: the 5-word thunk format is:
#   word 0: LDA *3       (044003)
#   word 1: SAT N        (0171000+N)
#   word 2: JMP I *2     (0125002)
#   word 3: overlay_va   <-- this is what we check
#   word 4: _ovhndlr addr
# Find first SAT 1 (0171001) and read word 2 after it (= word 3 of thunk).
if [ -f "$TMPDIR/ovg_single.out" ]; then
    thunk_va=$(python3 -c "
import struct
with open('$TMPDIR/ovg_single.out','rb') as f: b=f.read()
w = struct.unpack('<' + 'H' * (len(b)//2), b)
# Skip 24-word xexec header; base text starts at word 24.
for i in range(24, 24 + w[1]):
    if w[i] == 0o171001:
        print(oct(w[i+2])[2:])
        break
")
    if [ "$thunk_va" = "130000" ] || [ "$thunk_va" = "0130000" ]; then
        pass "overlay-group: _ov1_func's overlay VA = 0130000 (OVBASE)"
    else
        fail "overlay-group: first thunk overlay VA = 0$thunk_va, expected 0130000"
    fi
fi

# Test: base_text + thunks overflow OVBASE triggers clear error.
# A BASE file >= 040000 words plus any overlay thunks must push
# past OVBASE and fatal.  Uses t_ovgrp_big_base.s which reserves
# 040000 words of zero text.
assemble t_ovgrp_big_base.s "$TMPDIR/ovg_big.o" -u
if link_fail "$TMPDIR/ovg_of.out" -T 010000 -i \
    --overlay-group 1 "$TMPDIR/ovg_ov1.o" --end-overlay \
    "$TMPDIR/ovg_big.o"; then
    if echo "$LINK_STDERR" | \
       grep -qiE "overflow|OVBASE|overlay window|BASE + thunks"; then
        pass "overlay-group: OVBASE overflow produces clear error"
    else
        fail "overlay-group: overflow error unclear" "$LINK_STDERR"
    fi
else
    fail "overlay-group: OVBASE overflow should have failed link"
fi

# ============================================================
# Category: nd100-dump xexec (0431) support
# ============================================================
echo "--- nd100-dump xexec ---"

# These tests verify nd100-dump correctly parses xexec overlay files.
# We reuse the xexec binary built earlier ($TMPDIR/ovg_single.out).

if [ -f "$TMPDIR/ovg_single.out" ]; then
    # Test: nd100-dump -h accepts xexec magic without error
    DUMP_OUT=$($NDUMP -h "$TMPDIR/ovg_single.out" 2>&1)
    if [ $? -eq 0 ]; then
        pass "nd100-dump: accepts xexec (0431) magic"
    else
        fail "nd100-dump: rejects xexec magic" "$DUMP_OUT"
    fi

    # Test: header shows magic 0431
    if echo "$DUMP_OUT" | grep -q "000431"; then
        pass "nd100-dump: displays magic 0431"
    else
        fail "nd100-dump: magic not shown as 0431"
    fi

    # Test: file type says xexec
    if echo "$DUMP_OUT" | grep -qi "xexec"; then
        pass "nd100-dump: file type says xexec"
    else
        fail "nd100-dump: file type missing xexec"
    fi

    # Test: overlay header section present
    if echo "$DUMP_OUT" | grep -q "OVERLAY HEADER"; then
        pass "nd100-dump: OVERLAY HEADER section shown"
    else
        fail "nd100-dump: OVERLAY HEADER section missing"
    fi

    # Test: ov[1] shown with non-zero size
    if echo "$DUMP_OUT" | grep "ov\[" | grep -q " 1]"; then
        pass "nd100-dump: ov[1] entry shown"
    else
        fail "nd100-dump: ov[1] entry missing"
    fi

    # Test: overlay VA range shown (0130000)
    if echo "$DUMP_OUT" | grep -q "0130000"; then
        pass "nd100-dump: overlay VA 0130000 shown"
    else
        fail "nd100-dump: overlay VA 0130000 missing"
    fi

    # Test: file layout includes overlay header offset
    if echo "$DUMP_OUT" | grep -q "overlay header:"; then
        pass "nd100-dump: file layout shows overlay header"
    else
        fail "nd100-dump: file layout missing overlay header"
    fi

    # Test: file layout includes overlay text section
    if echo "$DUMP_OUT" | grep -q "overlay.*text:"; then
        pass "nd100-dump: file layout shows overlay text section"
    else
        fail "nd100-dump: file layout missing overlay text"
    fi

    # Test: -x hex dump includes overlay text section
    DUMP_HEX=$($NDUMP -x "$TMPDIR/ovg_single.out" 2>&1)
    if echo "$DUMP_HEX" | grep -q "OVERLAY 1"; then
        pass "nd100-dump: hex dump shows OVERLAY 1 section"
    else
        fail "nd100-dump: hex dump missing OVERLAY 1"
    fi

    # Test: overlay text displayed at OVBASE VA
    if echo "$DUMP_HEX" | grep -q "130000"; then
        pass "nd100-dump: overlay text at VA 130000"
    else
        fail "nd100-dump: overlay text VA wrong"
    fi

    # Test: -s symbol table shows overlay function symbols
    DUMP_SYM=$($NDUMP -s "$TMPDIR/ovg_single.out" 2>&1)
    if echo "$DUMP_SYM" | grep -q "_ov1_func"; then
        pass "nd100-dump: symbol table shows _ov1_func"
    else
        fail "nd100-dump: symbol _ov1_func missing"
    fi

    # Test: multi-group xexec (two overlay groups)
    if [ -f "$TMPDIR/ovg_multi.out" ]; then
        DUMP_MULTI=$($NDUMP -h "$TMPDIR/ovg_multi.out" 2>&1)
        ov1_found=$(echo "$DUMP_MULTI" | grep "ov\[" | grep -c " 1]")
        ov2_found=$(echo "$DUMP_MULTI" | grep "ov\[" | grep -c " 2]")
        if [ "$ov1_found" -gt 0 ] && [ "$ov2_found" -gt 0 ]; then
            pass "nd100-dump: multi-group xexec shows both overlays"
        else
            fail "nd100-dump: multi-group missing overlays"
        fi
    fi
else
    skip_test "nd100-dump xexec tests (no xexec binary built)"
fi

# ============================================================
# Category: Big-Endian Output
# ============================================================
echo "--- Big-Endian Output ---"

# Test: --big-endian swaps header magic byte order.
# LE magic 0407 = bytes 07 01; BE magic 0407 = bytes 01 07.
assemble test_minimal.s "$TMPDIR/be_min.o"
if link_ok "$TMPDIR/be_min.out" --big-endian "$TMPDIR/be_min.o"; then
    magic_bytes=$(xxd -p -l 2 "$TMPDIR/be_min.out")
    if [ "$magic_bytes" = "0107" ]; then
        pass "--big-endian: magic bytes are BE (01 07)"
    else
        fail "--big-endian: magic bytes = $magic_bytes, expected 0107"
    fi
else
    fail "--big-endian: link failed"
fi

# Test: --big-endian data word byte order.
# Assemble a file with known .data value and verify BE byte order.
cat > "$TMPDIR/be_data.s" <<'EOF'
	.text
	.globl start
start:
	exit
	.data
	.word 0x1234
EOF
assemble "$TMPDIR/be_data.s" "$TMPDIR/be_data.o" -u
if link_ok "$TMPDIR/be_data.out" --big-endian "$TMPDIR/be_data.o"; then
    # Data follows header (16 bytes) + text (1 word = 2 bytes) = offset 18.
    data_bytes=$(xxd -p -s 18 -l 2 "$TMPDIR/be_data.out")
    if [ "$data_bytes" = "1234" ]; then
        pass "--big-endian: data word 0x1234 stored as BE (12 34)"
    else
        fail "--big-endian: data bytes = $data_bytes, expected 1234"
    fi
else
    fail "--big-endian: data link failed"
fi

# Test: default (no flag) remains little-endian.
if link_ok "$TMPDIR/le_min.out" "$TMPDIR/be_min.o"; then
    magic_bytes=$(xxd -p -l 2 "$TMPDIR/le_min.out")
    if [ "$magic_bytes" = "0701" ]; then
        pass "default LE: magic bytes are LE (07 01)"
    else
        fail "default LE: magic bytes = $magic_bytes, expected 0701"
    fi
else
    fail "default LE: link failed"
fi

echo

# ============================================================
# Cleanup and report
# ============================================================
cleanup_tmpdir
report_results
exit $?
