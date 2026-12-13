# ND-500 ARITHMETIC_EXTENDED Instructions Test
# Tests arithmetic operations with proper workarounds

.data
test_var_0:     .long 100
test_var_1:     .long 50
test_var_2:     .long -10
temp_storage:   .long 0
temp_scratch2:  .long 0
error_code:     .long 0

.text

_start:
    # Initialize base register for data addressing
    b := $test_var_0

    # Test 1: NEG operation
    w1 := $1
    w4 := $42
    w4 neg               # Negate w4 (result: -42)

    # Test 2: ADD with memory
    w1 := $2
    w4 := $10
    w3 := $20
    w3 =: b.4            # Store operand to memory
    w4 + b.4             # w4 = 10 + 20 = 30

    # Test 3: SUB with memory
    w1 := $3
    w4 := $50
    w3 := $20
    w3 =: b.4            # Store operand to memory
    w4 - b.4             # w4 = 50 - 20 = 30

    # NOTE: Multiply and divide instructions need investigation
    # FIXME: w4 * b.4     # Multiply - syntax unknown
    # FIXME: w4 / b.4     # Divide - syntax unknown

_success:
    w1 := $0
    w1 =: error_code
    bp                                  # Breakpoint (no register changes)
    ret                                 # Return (no register changes)

_error:
    w1 =: error_code
    bp                                  # Breakpoint (no register changes)
    go _error:h
