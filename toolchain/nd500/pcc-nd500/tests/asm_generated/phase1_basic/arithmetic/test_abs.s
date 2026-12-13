# Test: ARITHMETIC - Absolute Value
# Class: ARITHMETIC
# Expected: Compute absolute value of signed integers

.data
error_code:     .long 0
temp_storage:   .long 0
zero_val:       .long 0

.text
_start:
    # Initialize base register
    b := $temp_storage

    # ========================================
    # Test 1: Absolute value of positive number
    # ========================================
    w1 := $1                   # Test number
    w4 := $42                  # Positive value
    # abs(42) = 42, already positive

    w4 =:  temp_storage
    w3 := $42
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 2: Absolute value of negative number
    # ========================================
    w1 := $2
    w4 := $-42                 # Negative value
    # Need to negate: abs(-42) = 42
    w3 := $0
    # Workaround: w3 - w4 -> use memory
    w4 =: b.4    # Store operand to memory
    w3 - b.4                    # w3 = 0 - (-42) = 42

    w3 =:  temp_storage
    w3 := $42
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 3: Absolute value of zero
    # ========================================
    w1 := $3
    w4 := $0
    # abs(0) = 0

    w4 =:  temp_storage
    w3 := $0
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 4: Absolute value of -1
    # ========================================
    w1 := $4
    w4 := $-1
    w3 := $0
    # Workaround: w3 - w4 -> use memory
    w4 =: b.4    # Store operand to memory
    w3 - b.4                    # w3 = 0 - (-1) = 1

    w3 =:  temp_storage
    w3 := $1
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 5: Absolute value preserves positive
    # ========================================
    w1 := $5
    w4 := $100
    # Already positive

    w4 =:  temp_storage
    w3 := $100
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # All tests passed
    # ========================================

_success:
    w1 := $0                   # Success code
    w1 =: error_code
    bp                                  # Execute instruction
    ret                                 # Return (no register changes)

_error:
    # Test failed - w1 contains test number
    w1 =: error_code
    bp                                  # Execute instruction
    go _error:h                # Hang
