# Test: MOVE - Simple constant moves
# Class: MOVE
# Expected: Load immediate constants successfully

.data
error_code:     .long 0

.text
_start:
    # Initialize base register
    b := $error_code

    # ========================================
    # Test 1: Load constant 42
    # ========================================
    w1 := $1
    w4 := $42
    w3 := $42
    w3 =: b.0    # Store for comparison
    w4 comp b.0                         # Compare w4 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 2: Load constant 0
    # ========================================
    w1 := $2
    w4 := $0
    w3 := $0
    w3 =: b.0    # Store for comparison
    w4 comp b.0                         # Compare w4 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 3: Load constant 100
    # ========================================
    w1 := $3
    w4 := $100
    w3 := $100
    w3 =: b.0    # Store for comparison
    w4 comp b.0                         # Compare w4 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # All tests passed
    # ========================================

_success:
    w1 := $0
    w1 =: error_code
    bp                                  # Breakpoint (no register changes)
    ret                                 # Return (no register changes)

_error:
    w1 =: error_code
    bp                                  # Breakpoint (no register changes)
    go _error:h
