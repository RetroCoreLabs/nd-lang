# Test: MOVE - Addressing Modes
# Class: MOVE
# Expected: Test various addressing modes for move operations

.data
test_array:     .long 10, 20, 30, 40, 50
test_var:       .long 100
error_code:     .long 0
temp_storage:   .long 0

.text
_start:
    # Initialize base register to point to data section
    b := $test_array

    # ========================================
    # Test 1: Direct addressing
    # ========================================
    w1 := $1                   # Test number
    w4 := test_var             # Direct address

    w4 =: temp_storage
    w3 := $100
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 2: Base register + offset (0)
    # ========================================
    w1 := $2
    w4 := b.0                  # b + 0 (test_array[0])

    w4 =: temp_storage
    w3 := $10
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 3: Base register + offset (4)
    # ========================================
    w1 := $3
    w4 := b.4                  # b + 4 (test_array[1])

    w4 =: temp_storage
    w3 := $20
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 4: Base register + offset (8)
    # ========================================
    w1 := $4
    w4 := b.8                  # b + 8 (test_array[2])

    w4 =: temp_storage
    w3 := $30
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 5: Base register + offset (12)
    # ========================================
    w1 := $5
    w4 := b.12                 # b + 12 (test_array[3])

    w4 =: temp_storage
    w3 := $40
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
