# Test: LOGICAL - XOR Operations
# Class: LOGICAL
# Expected: Bitwise XOR operations

.data
error_code:     .long 0
temp_storage:   .long 0

.text
_start:
    # Initialize base register
    b := $temp_storage

    # ========================================
    # Test 1: XOR with zero (identity)
    # ========================================
    w1 := $1                   # Test number
    w4 := $0x12345678
    w3 := $0
    # Workaround: w4 ^ w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 ^ b.4                    # w4 = 0x12345678

    w4 =:  temp_storage
    w3 := $0x12345678
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0
    if >< go _error:h

    # ========================================
    # Test 2: XOR with self (zero result)
    # ========================================
    w1 := $2
    w4 := $0xAAAAAAAA
    w3 := $0xAAAAAAAA
    # Workaround: w4 ^ w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 ^ b.4                    # w4 = 0

    w4 =:  temp_storage
    w3 := $0
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0
    if >< go _error:h

    # ========================================
    # Test 3: XOR with all bits (complement)
    # ========================================
    w1 := $3
    w4 := $0x12345678
    w3 := $0xFFFFFFFF
    # Workaround: w4 ^ w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 ^ b.4                    # w4 = 0xEDCBA987 (complement)

    w4 =:  temp_storage
    w3 := $0xEDCBA987
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0
    if >< go _error:h

    # ========================================
    # Test 4: XOR complementary values
    # ========================================
    w1 := $4
    w4 := $0xAAAAAAAA          # 10101010...
    w3 := $0x55555555          # 01010101...
    # Workaround: w4 ^ w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 ^ b.4                    # w4 = 0xFFFFFFFF

    w4 =:  temp_storage
    w3 := $0xFFFFFFFF
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0
    if >< go _error:h

    # ========================================
    # Test 5: XOR for bit toggling
    # ========================================
    w1 := $5
    w4 := $0xFF00FF00
    w3 := $0x0F0F0F0F
    # Workaround: w4 ^ w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 ^ b.4                    # w4 = 0xF00FF00F

    w4 =:  temp_storage
    w3 := $0xF00FF00F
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
