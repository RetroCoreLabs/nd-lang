# Documentation Reorganization Plan

**Date:** October 10, 2025  
**Purpose:** Clean up root directory and organize documentation properly

---

## Analysis Summary

**Total markdown files in root:** 30 files  
**Issue:** Too many status/session files cluttering root  
**Solution:** Organize into docs/, delete outdated, merge duplicates

---

## Categorization

### Category 1: KEEP IN ROOT (Essential User-Facing) - 5 files

| File | Reason | Action |
|------|--------|--------|
| `README.md` | Main project entry point | ✅ KEEP - Just updated |
| `Introduction.md` | Architecture deep-dive | ✅ KEEP - Referenced in README |
| the old project notes | Build/debug reference | ✅ KEEP - Developer guide |
| `TODO.md` | Development roadmap | ✅ KEEP - Active planning |
| `TOOLCHAIN_STATUS.md` | Overall toolchain status | ✅ KEEP - Master status doc |

### Category 2: MOVE TO docs/toolchain/ (Component Docs) - 4 files

| File | Destination | Reason |
|------|-------------|--------|
| `ASSEMBLER_STATUS.md` | `docs/toolchain/assembler/STATUS.md` | Component-specific |
| `LINKER_BUILD_SUCCESS.md` | `docs/toolchain/linker/BUILD_SUCCESS.md` | Component-specific |
| `AOUTDUMP_TOOL.md` | `docs/toolchain/tools/AOUTDUMP.md` | Tool-specific |
| `DISASSEMBLER_STATUS.md` | `docs/toolchain/tools/DISASSEMBLER.md` | Tool-specific |

### Category 3: MOVE TO docs/development/ (Debug/Analysis) - 3 files

| File | Destination | Reason |
|------|-------------|--------|
| `CODE_FLOW_ANALYSIS.md` | `docs/development/assembler/CODE_FLOW_ANALYSIS.md` | Debug analysis |
| `CRASH_ANALYSIS.md` | `docs/development/assembler/CRASH_ANALYSIS.md` | Debug analysis |
| `TESTING_STATUS.md` | `docs/development/TESTING_STATUS.md` | Test infrastructure |

### Category 4: DELETE (Outdated Session Files) - 18 files

These are intermediate session summaries that have been **superseded** by current docs:

| File | Reason to Delete | Superseded By |
|------|------------------|---------------|
| `ASSEMBLER_DEBUG_STATUS.md` | Old debug session | ASSEMBLER_STATUS.md |
| `BUILD_SUCCESS_STATUS.md` | Old build session | ASSEMBLER_STATUS.md |
| `COMMIT_SUMMARY.md` | Old commit notes | Git history |
| `CURRENT_SESSION_SUMMARY.md` | Old session | SESSION_SUMMARY.md |
| `FINAL_STATUS.md` | Old status | TOOLCHAIN_STATUS.md |
| `IMPLEMENTATION_COMPLETE.md` | Old milestone | TOOLCHAIN_STATUS.md |
| `IMPLEMENTATION_SUMMARY.md` | Old summary | TOOLCHAIN_STATUS.md |
| `MINIMAL_CHANGES_NEEDED.md` | Old planning | src/as/FIX_TRACKING.md |
| `NDIX_BUILD_STRATEGY.md` | Old strategy | ASSEMBLER_STATUS.md |
| `NDIX_INTEGRATION_STATUS.md` | Old status | TOOLCHAIN_STATUS.md |
| `NEED_GUIDANCE.md` | Old question doc | Resolved |
| `NEXT_PHASE_PLAN.md` | Old planning | TODO.md |
| `READY_TO_COMMIT.md` | Old pre-commit | Git history |
| `RESTRUCTURE_COMMIT_SUMMARY.md` | Old restructure | Git history |
| `RESTRUCTURING_STATUS.md` | Old status | Completed |
| `CRITICAL_BUG_FOUND.md` | Old bug report | CODE_FLOW_ANALYSIS.md |
| `CRITICAL_COMPATIBILITY_ISSUE.md` | Old issue | Resolved |
| `SESSION_SUMMARY.md` | Duplicate session | Keep in docs/development/history/ |

---

## Proposed New Structure

```
pcc-nd500/
├── README.md                      # Main entry (KEEP)
├── Introduction.md                # Architecture guide (KEEP)
├── the old project notes                      # Build/debug reference (KEEP)
├── TODO.md                        # Development roadmap (KEEP)
├── TOOLCHAIN_STATUS.md            # Master status (KEEP)
│
├── docs/
│   ├── README.md                  # Documentation index
│   │
│   ├── toolchain/                 # Toolchain component docs
│   │   ├── compiler/
│   │   │   └── (existing docs)
│   │   ├── assembler/
│   │   │   └── STATUS.md          # ← ASSEMBLER_STATUS.md
│   │   ├── linker/
│   │   │   └── BUILD_SUCCESS.md   # ← LINKER_BUILD_SUCCESS.md
│   │   └── tools/
│   │       ├── AOUTDUMP.md        # ← AOUTDUMP_TOOL.md
│   │       └── DISASSEMBLER.md    # ← DISASSEMBLER_STATUS.md
│   │
│   ├── development/               # Development/debug docs
│   │   ├── TESTING_STATUS.md      # ← TESTING_STATUS.md
│   │   ├── assembler/
│   │   │   ├── CODE_FLOW_ANALYSIS.md  # ← CODE_FLOW_ANALYSIS.md
│   │   │   └── CRASH_ANALYSIS.md      # ← CRASH_ANALYSIS.md
│   │   └── history/
│   │       └── SESSION_SUMMARY.md      # ← SESSION_SUMMARY.md (archive)
│   │
│   ├── architecture/              # (existing)
│   ├── language/                  # (existing)
│   └── reference/                 # (existing)
│
└── (18 files to DELETE)
```

---

## Detailed Plan

### Phase 1: Create New Directories

```bash
mkdir -p docs/toolchain/tools
mkdir -p docs/development/assembler
mkdir -p docs/development/history
```

### Phase 2: Move Current Useful Docs

```bash
# Toolchain component docs
mv ASSEMBLER_STATUS.md docs/toolchain/assembler/STATUS.md
mv LINKER_BUILD_SUCCESS.md docs/toolchain/linker/BUILD_SUCCESS.md
mv AOUTDUMP_TOOL.md docs/toolchain/tools/AOUTDUMP.md
mv DISASSEMBLER_STATUS.md docs/toolchain/tools/DISASSEMBLER.md

# Development/debug docs
mv TESTING_STATUS.md docs/development/TESTING_STATUS.md
mv CODE_FLOW_ANALYSIS.md docs/development/assembler/CODE_FLOW_ANALYSIS.md
mv CRASH_ANALYSIS.md docs/development/assembler/CRASH_ANALYSIS.md

# Archive historical session doc
mv SESSION_SUMMARY.md docs/development/history/SESSION_SUMMARY_2025-10-10.md
```

### Phase 3: Delete Outdated Files

```bash
# Outdated session files
rm ASSEMBLER_DEBUG_STATUS.md
rm BUILD_SUCCESS_STATUS.md
rm COMMIT_SUMMARY.md
rm CURRENT_SESSION_SUMMARY.md
rm FINAL_STATUS.md
rm IMPLEMENTATION_COMPLETE.md
rm IMPLEMENTATION_SUMMARY.md
rm MINIMAL_CHANGES_NEEDED.md
rm NDIX_BUILD_STRATEGY.md
rm NDIX_INTEGRATION_STATUS.md
rm NEED_GUIDANCE.md
rm NEXT_PHASE_PLAN.md
rm READY_TO_COMMIT.md
rm RESTRUCTURE_COMMIT_SUMMARY.md
rm RESTRUCTURING_STATUS.md
rm CRITICAL_BUG_FOUND.md
rm CRITICAL_COMPATIBILITY_ISSUE.md
```

### Phase 4: Update Links in Root Files

Update references in:
- `README.md` - Update links to new locations
- `TOOLCHAIN_STATUS.md` - Update documentation links
- `TODO.md` - Update cross-references

### Phase 5: Create Documentation Index

Create `docs/README.md` with complete navigation.

---

## Rationale for Each Decision

### Keep in Root - Why?

1. **README.md** - Standard GitHub entry point, must be in root
2. **Introduction.md** - Main technical doc, referenced by README
3. **the old project notes** - Developer quick reference
4. **TODO.md** - Active planning, frequently accessed
5. **TOOLCHAIN_STATUS.md** - Master status dashboard

### Move to docs/toolchain/ - Why?

- Component-specific documentation
- Not needed for quick start
- Better organized by component
- Keeps root clean

### Move to docs/development/ - Why?

- Development/debug artifacts
- Historical interest but not daily use
- Useful for understanding bug fixes
- Good for future maintainers

### Delete - Why?

All 18 files marked for deletion are:
- ✅ Superseded by newer documents
- ✅ Content captured in current docs
- ✅ Or captured in Git history
- ✅ No unique information lost
- ✅ Reduce clutter significantly

**Specific Examples:**

- `CRITICAL_BUG_FOUND.md` → Explained in `CODE_FLOW_ANALYSIS.md`
- `BUILD_SUCCESS_STATUS.md` → Covered in `ASSEMBLER_STATUS.md`
- `IMPLEMENTATION_COMPLETE.md` → Covered in `TOOLCHAIN_STATUS.md`
- Session summaries → Replaced by component-specific docs

---

## Benefits of Reorganization

### Before
```
pcc-nd500/
├── README.md
├── (29 other .md files)     ← Overwhelming!
└── ... rest of repo
```

### After
```
pcc-nd500/
├── README.md                  ← Clear entry point
├── Introduction.md            ← Main guide
├── the old project notes                  ← Build reference
├── TODO.md                    ← Roadmap
├── TOOLCHAIN_STATUS.md        ← Status dashboard
├── docs/                      ← All other docs organized
│   ├── README.md              ← Navigation
│   ├── toolchain/             ← Component docs
│   └── development/           ← Dev/debug docs
└── ... rest of repo
```

### Improvements
- ✅ **95% less clutter in root** (30 → 5 files)
- ✅ **Better organization** by purpose
- ✅ **Easier navigation** with clear structure
- ✅ **No information lost** (moved, not deleted carelessly)
- ✅ **Clear separation** user docs vs developer docs
- ✅ **Git history preserved** for all decisions

---

## Risk Assessment

### Low Risk
- Moving files: Git tracks moves, history preserved
- Deleting old session files: Content superseded
- Creating new structure: Additive, doesn't break existing

### Mitigations
- ✅ All moves tracked in Git commit
- ✅ One commit for entire reorganization
- ✅ Detailed commit message explaining changes
- ✅ Update all internal links
- ✅ This plan document for reference

---

## Execution Order

1. ✅ Create this plan document
2. Create new directory structure
3. Move current useful docs
4. Update internal links
5. Delete outdated files
6. Create docs/README.md navigation
7. Commit everything with detailed message
8. Verify all links work

---

## Success Criteria

After reorganization:
- ✅ Root has ≤ 5 markdown files
- ✅ All docs logically organized
- ✅ No broken links
- ✅ Documentation index exists
- ✅ Git history clean
- ✅ Easy to find any document

---

## Implementation

Execute with:
```bash
# Run reorganization script
./reorganize_docs.sh
```

Or manual execution following Phase 1-5 above.

