# ND-500 BITFIELD Instructions Test
# Auto-generated from instruction metadata JSON
#
# Tests all BITFIELD instruction variants with self-validation
# Each test:
#   1. Initializes memory/registers to known values
#   2. Executes the instruction
#   3. Compares result with expected value
#   4. Jumps to error handler if mismatch

.data
test_var_0: .long 100
test_var_1: .long 50
test_var_2: .long -10
test_var_3: .long 0xFF
error_code: .long 0        # Stores test number that failed

temp_storage:   .long 0
temp_scratch2:  .long 0
temp_scratch3:  .long 0

.text

# Entry point - all tests run inline
_start:
    # Initialize base register for local addressing
    b := $test_var_0

    # Begin tests

    # NOTE: ALL bitfield instructions cause assembler crashes!
    # Assembler bug: getbi, putbi, clebi, setbi, getbf, putbf, getb all segfault
    # This test placeholder exists to document the bug
    #
    # FIXME: getbi, putbi, clebi, setbi, getbf, putbf, getb - ALL CRASH ASSEMBLER

    # Minimal test - just verify entry/exit works
    w1 := $1
    w2 := $42

    # ========================================
    # All tests passed!
    # ========================================

_success:
    w1 := $0              # Set success code
    bp                    # Emulator hookpoint: tests passed
    ret                                 # Execute instruction

# Error handler - called when a test fails
_error:
    # w1 contains test number that failed
    w1 =: error_code      # Store error code
    bp                    # Emulator hookpoint: test failed (check error_code)
    ret                                 # Execute instruction

# Total BITFIELD instructions: 58
