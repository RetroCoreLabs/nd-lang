# Test: ARITHMETIC - Compare Operations
# Class: ARITHMETIC
# Expected: Test comparison with condition codes

.data
error_code:     .long 0
temp_storage:   .long 0

.text
_start:
    # Initialize base register
    b := $temp_storage

    # ========================================
    # Test 1: Compare equal values
    # ========================================
    w1 := $1                   # Test number
    w2 := $42
    w3 := $42
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h          # Should NOT branch

    # ========================================
    # Test 2: Compare unequal values (less than)
    # ========================================
    w1 := $2
    w2 := $10
    w3 := $20
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if = go _error:h           # Should NOT branch (not equal)

    # ========================================
    # Test 3: Compare unequal values (greater than)
    # ========================================
    w1 := $3
    w2 := $50
    w3 := $30
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if = go _error:h           # Should NOT branch (not equal)

    # ========================================
    # Test 4: Compare with zero (equal)
    # ========================================
    w1 := $4
    w2 := $0
    w3 := $0
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h          # Should NOT branch

    # ========================================
    # Test 5: Compare with zero (not equal)
    # ========================================
    w1 := $5
    w2 := $42
    w3 := $0
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if = go _error:h           # Should NOT branch (not equal)

    # ========================================
    # Test 6: Compare negative values
    # ========================================
    w1 := $6
    w2 := $-10
    w3 := $-10
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h          # Should NOT branch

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
