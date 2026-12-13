# Test: LOGICAL - NOT Operations
# Class: LOGICAL
# Expected: Bitwise NOT (complement) operations

.data
error_code:     .long 0
temp_storage:   .long 0

.text
_start:
    # Initialize base register
    b := $temp_storage

    # ========================================
    # Test 1: NOT of zero
    # ========================================
    w1 := $1                   # Test number
    w4 := $0
    w3 := $0xFFFFFFFF
    # Workaround: w3 ^ w4 -> use memory
    w4 =: b.4    # Store operand to memory
    w3 ^ b.4                    # NOT via XOR with all 1s

    w3 =:  temp_storage
    w3 := $0xFFFFFFFF
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0
    if >< go _error:h

    # ========================================
    # Test 2: NOT of all bits set
    # ========================================
    w1 := $2
    w4 := $0xFFFFFFFF
    w3 := $0xFFFFFFFF
    # Workaround: w3 ^ w4 -> use memory
    w4 =: b.4    # Store operand to memory
    w3 ^ b.4                    # ~0xFFFFFFFF = 0

    w3 =:  temp_storage
    w3 := $0
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0
    if >< go _error:h

    # ========================================
    # Test 3: NOT of pattern
    # ========================================
    w1 := $3
    w4 := $0xAAAAAAAA
    w3 := $0xFFFFFFFF
    # Workaround: w3 ^ w4 -> use memory
    w4 =: b.4    # Store operand to memory
    w3 ^ b.4                    # ~0xAAAAAAAA = 0x55555555

    w3 =:  temp_storage
    w3 := $0x55555555
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0
    if >< go _error:h

    # ========================================
    # Test 4: Double NOT (identity)
    # ========================================
    w1 := $4
    w4 := $0x12345678
    w3 := $0xFFFFFFFF
    # Workaround: w3 ^ w4 -> use memory
    w4 =: b.4    # Store operand to memory
    w3 ^ b.4                    # First NOT
    w3 =:  temp_storage
    w4 := temp_storage
    w3 := $0xFFFFFFFF
    # Workaround: w3 ^ w4 -> use memory
    w4 =: b.4    # Store operand to memory
    w3 ^ b.4                    # Second NOT

    w3 =:  temp_storage
    w3 := $0x12345678
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0
    if >< go _error:h

    # ========================================
    # Test 5: NOT alternating pattern
    # ========================================
    w1 := $5
    w4 := $0x55555555          # 01010101...
    w3 := $0xFFFFFFFF
    # Workaround: w3 ^ w4 -> use memory
    w4 =: b.4    # Store operand to memory
    w3 ^ b.4                    # ~0x55555555 = 0xAAAAAAAA

    w3 =:  temp_storage
    w3 := $0xAAAAAAAA
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0
    if >< go _error:h

    # ========================================
    # All tests passed
    # ========================================

_success:
    w1 := $0                   # Success code
    w1 =: error_code
    bp                         # Breakpoint for emulator
    ret

_error:
    # Test failed - w1 contains test number
    w1 =: error_code
    bp                         # Breakpoint for emulator
    go _error:h                # Hang
