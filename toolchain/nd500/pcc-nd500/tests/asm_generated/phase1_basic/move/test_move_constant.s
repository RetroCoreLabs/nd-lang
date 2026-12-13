# Test: MOVE - Constant to Register
# Class: MOVE
# Expected: Load immediate constants into registers

.data
test_var_0:     .long 100
test_var_1:     .long 50
error_code:     .long 0
temp_storage:   .long 0

.text
_start:
    # Initialize base register
    b := $temp_storage

    # ========================================
    # Test 1: Load 8-bit constant
    # ========================================
    w1 := $1                   # Test number
    w4 := $42                  # Load constant 42

    # Validate - store to memory and load back to check
    w4 =:  temp_storage
    w3 := $42                  # Expected value
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 2: Load 16-bit constant
    # ========================================
    w1 := $2
    w4 := $0x1234              # Load 16-bit constant

    w4 =:  temp_storage
    w3 := $0x1234
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 3: Load 32-bit constant
    # ========================================
    w1 := $3
    w4 := $0x12345678          # Load 32-bit constant

    w4 =:  temp_storage
    w3 := $0x12345678
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 4: Load zero
    # ========================================
    w1 := $4
    w4 := $0                   # Load zero

    w4 =:  temp_storage
    w3 := $0
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 5: Load negative constant
    # ========================================
    w1 := $5
    w4 := $-1                  # Load -1 (all bits set)

    w4 =:  temp_storage
    w3 := $-1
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
