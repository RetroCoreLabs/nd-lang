# Test: MOVE - Memory Operations
# Class: MOVE
# Expected: Load from and store to memory

.data
test_var_0:     .long 100
test_var_1:     .long 50
test_var_2:     .long 0x1234
test_var_3:     .long 0xFFFF
error_code:     .long 0
temp_storage:   .long 0

.text
_start:
    # Initialize base register
    b := $temp_storage

    # ========================================
    # Test 1: Load from memory (word)
    # ========================================
    w1 := $1                   # Test number
    w4 := test_var_0           # Load from memory

    w4 =:  temp_storage
    w3 := $100                 # Expected value
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 2: Store to memory (word)
    # ========================================
    w1 := $2
    w4 := $0x5678              # Value to store
    w move $0x5678,temp_storage         # Execute instruction

    # Verify stored value
    w2 := temp_storage
    w3 := $0x5678
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 3: Load using base register
    # ========================================
    w1 := $3
    w4 := b.0                  # Load using base+offset

    w4 =:  temp_storage
    w3 := $100                 # test_var_0 value
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 4: Store using base register
    # ========================================
    w1 := $4
    w move $999,b.20                    # Execute instruction

    # Verify stored value
    w2 := temp_storage
    w3 := $999
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 5: Memory to memory copy (via register)
    # ========================================
    w1 := $5
    w4 := test_var_2           # Load source
    w4 =:  temp_storage       # Store to dest

    # Verify copied value
    w2 := temp_storage
    w3 := $0x1234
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
