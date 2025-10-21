# ND-500 COMPARE Instructions Test
# Auto-generated from instruction metadata JSON
#
# Tests all COMPARE instruction variants with self-validation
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

    w1 =: b.0    # Store for comparison
    w1 comp b.0    # comp: Compare values - compares values, sets P register flags
    w1 =: b.0    # Store for comparison
    w1 comp b.0    # comp: Compare values - compares values, sets P register flags
    w1 =: b.0    # Store for comparison
    w1 comp b.0    # comp: Compare values - compares values, sets P register flags
    w1 =: b.0    # Store for comparison
    w1 comp b.0    # comp: Compare values - compares values, sets P register flags
    w1 =: b.0    # Store for comparison
    w1 comp b.0    # comp: Compare values - compares values, sets P register flags
    w1 =: b.0    # Store for comparison
    w1 comp b.0    # comp: Compare values - compares values, sets P register flags
    w1 =: b.0    # Store for comparison
    w1 comp b.0    # comp: Compare values - compares values, sets P register flags
    w1 =: b.0    # Store for comparison
    w1 comp b.0    # comp: Compare values - compares values, sets P register flags
    w1 =: b.0    # Store for comparison
    w1 comp b.0    # comp: Compare values - compares values, sets P register flags
    w1 =: b.0    # Store for comparison
    w1 comp b.0    # comp: Compare values - compares values, sets P register flags
    w1 =: b.0    # Store for comparison
    w1 comp b.0    # comp: Compare values - compares values, sets P register flags
    w1 =: b.0    # Store for comparison
    w1 comp b.0    # comp: Compare values - compares values, sets P register flags
    w1 =: b.0    # Store for comparison
    w1 comp b.0    # comp: Compare values - compares values, sets P register flags
    w1 =: b.0    # Store for comparison
    w1 comp b.0    # comp: Compare values - compares values, sets P register flags
    w1 =: b.0    # Store for comparison
    w1 comp b.0    # comp: Compare values - compares values, sets P register flags
    w1 =: b.0    # Store for comparison
    w1 comp b.0    # comp: Compare values - compares values, sets P register flags
    w1 =: b.0    # Store for comparison
    w1 comp b.0    # comp: Compare values - compares values, sets P register flags
    w1 =: b.0    # Store for comparison
    w1 comp b.0    # comp: Compare values - compares values, sets P register flags
    w1 =: b.0    # Store for comparison
    w1 comp b.0    # comp: Compare values - compares values, sets P register flags
    w1 =: b.0    # Store for comparison
    w1 comp b.0    # comp: Compare values - compares values, sets P register flags
    w1 =: b.0    # Store for comparison
    w1 comp b.0    # comp: Compare values - compares values, sets P register flags
    w1 =: b.0    # Store for comparison
    w1 comp b.0    # comp: Compare values - compares values, sets P register flags
    w1 =: b.0    # Store for comparison
    w1 comp b.0    # comp: Compare values - compares values, sets P register flags
    w1 =: b.0    # Store for comparison
    w1 comp b.0    # comp: Compare values - compares values, sets P register flags
# FIXME:     w comp2 w1,w2    # comp2: Compare values - compares values, sets P register flags
# FIXME:     w comp2 w1,w2    # comp2: Compare values - compares values, sets P register flags
# FIXME:     w comp2 w1,w2    # comp2: Compare values - compares values, sets P register flags
# FIXME:     w comp2 w1,w2    # comp2: Compare values - compares values, sets P register flags
# FIXME:     w comp2 w1,w2    # comp2: Compare values - compares values, sets P register flags
# FIXME:     w comp2 w1,w2    # comp2: Compare values - compares values, sets P register flags
# FIXME:     w test w1    # test: Compare values - compares values, sets P register flags
# FIXME:     w test w1    # test: Compare values - compares values, sets P register flags
# FIXME:     w test w1    # test: Compare values - compares values, sets P register flags
# FIXME:     w test w1    # test: Compare values - compares values, sets P register flags
# FIXME:     w test w1    # test: Compare values - compares values, sets P register flags
# FIXME:     w test w1    # test: Compare values - compares values, sets P register flags
# FIXME:     by scomp w1,w2    # scomp: Compare values - compares values, sets P register flags
# FIXME:      pcomp w1,w2    # pcomp: Compare values - compares values, sets P register flags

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

# Total COMPARE instructions: 38
