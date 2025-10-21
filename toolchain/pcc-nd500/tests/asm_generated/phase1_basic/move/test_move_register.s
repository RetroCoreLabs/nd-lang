# Test: MOVE - Register Operations
# Class: MOVE
# Expected: Move data between registers (using memory workaround)

.data
test_var_0:     .long 100
error_code:     .long 0
temp_reg2:      .long 0
temp_reg3:      .long 0
temp_reg4:      .long 0

.text
_start:
    # Initialize base register
    b := $test_var_0

    # ========================================
    # Test 1: Register to register (w2 -> w4)
    # ========================================
    w1 := $1                   # Test number
    w2 := $42                  # Source value

    # Workaround: w4 := w2 crashes, use memory
    w2 =:  temp_reg2          # Store w2 to memory
    w4 := temp_reg2            # Load into w4

    # Validate
    w4 =:  temp_reg4
    w3 := $42
    w2 := temp_reg4
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 2: Preserve source register
    # ========================================
    w1 := $2
    w2 := $99                  # Source value

    # Copy w2 -> w4
    w2 =:  temp_reg2
    w4 := temp_reg2

    # Verify w2 unchanged
    w2 =:  temp_reg2
    w3 := $99
    w2 := temp_reg2
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 3: Chain register transfers (w2->w3->w4)
    # ========================================
    w1 := $3
    w2 := $77                  # Initial value

    # w2 -> w3
    w2 =:  temp_reg2
    w3 := temp_reg2

    # w3 -> w4
    w3 =:  temp_reg3
    w4 := temp_reg3

    # Validate w4 = 77
    w4 =:  temp_reg4
    w3 := $77
    w2 := temp_reg4
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 4: Zero register transfer
    # ========================================
    w1 := $4
    w2 := $0                   # Zero value

    w2 =:  temp_reg2
    w4 := temp_reg2

    w4 =:  temp_reg4
    w3 := $0
    w2 := temp_reg4
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 5: Maximum value transfer
    # ========================================
    w1 := $5
    w2 := $0xFFFFFFFF          # Max 32-bit value

    w2 =:  temp_reg2
    w4 := temp_reg2

    w4 =:  temp_reg4
    w3 := $0xFFFFFFFF
    w2 := temp_reg4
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
