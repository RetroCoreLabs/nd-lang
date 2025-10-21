# Test: ARITHMETIC - Increment and Decrement
# Class: ARITHMETIC
# Expected: Test increment and decrement operations

.data
test_var:       .long 100
error_code:     .long 0
temp_storage:   .long 0

.text
_start:
    # Initialize base register
    b := $temp_storage

    # ========================================
    # Test 1: Increment by 1
    # ========================================
    w1 := $1                   # Test number
    w4 := $10
    w3 := $1
    # Workaround: w4 + w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 + b.4                    # w4 = 10 + 1 = 11

    w4 =:  temp_storage
    w3 := $11
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 2: Decrement by 1
    # ========================================
    w1 := $2
    w4 := $10
    w3 := $1
    # Workaround: w4 - w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 - b.4                    # w4 = 10 - 1 = 9

    w4 =:  temp_storage
    w3 := $9
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 3: Increment from zero
    # ========================================
    w1 := $3
    w4 := $0
    w3 := $1
    # Workaround: w4 + w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 + b.4                    # w4 = 0 + 1 = 1

    w4 =:  temp_storage
    w3 := $1
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 4: Decrement to zero
    # ========================================
    w1 := $4
    w4 := $1
    w3 := $1
    # Workaround: w4 - w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 - b.4                    # w4 = 1 - 1 = 0

    w4 =:  temp_storage
    w3 := $0
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 5: Multiple increments
    # ========================================
    w1 := $5
    w4 := $0
    w3 := $1
    # Workaround: w4 + w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 + b.4                    # w4 = 1
    # Workaround: w4 + w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 + b.4                    # w4 = 2
    # Workaround: w4 + w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 + b.4                    # w4 = 3
    # Workaround: w4 + w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 + b.4                    # w4 = 4
    # Workaround: w4 + w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 + b.4                    # w4 = 5

    w4 =:  temp_storage
    w3 := $5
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
