# Test: LOGICAL - AND Operations
# Class: LOGICAL
# Expected: Bitwise AND operations

.data
error_code:     .long 0
temp_storage:   .long 0

.text
_start:
    # Initialize base register
    b := $temp_storage

    # ========================================
    # Test 1: AND with all bits set
    # ========================================
    w1 := $1                   # Test number
    w4 := $0xFFFFFFFF          # All bits set
    w3 := $0x0000FFFF          # Lower 16 bits set
    # Workaround: w4 & w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 & b.4                    # w4 = 0x0000FFFF

    w4 =:  temp_storage
    w3 := $0x0000FFFF
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0
    if >< go _error:h

    # ========================================
    # Test 2: AND with zero
    # ========================================
    w1 := $2
    w4 := $0x12345678
    w3 := $0
    # Workaround: w4 & w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 & b.4                    # w4 = 0

    w4 =:  temp_storage
    w3 := $0
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0
    if >< go _error:h

    # ========================================
    # Test 3: AND identical values
    # ========================================
    w1 := $3
    w4 := $0xAAAAAAAA
    w3 := $0xAAAAAAAA
    # Workaround: w4 & w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 & b.4                    # w4 = 0xAAAAAAAA

    w4 =:  temp_storage
    w3 := $0xAAAAAAAA
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0
    if >< go _error:h

    # ========================================
    # Test 4: AND complementary values
    # ========================================
    w1 := $4
    w4 := $0xAAAAAAAA          # 10101010...
    w3 := $0x55555555          # 01010101...
    # Workaround: w4 & w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 & b.4                    # w4 = 0 (no common bits)

    w4 =:  temp_storage
    w3 := $0
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0
    if >< go _error:h

    # ========================================
    # Test 5: AND for bit masking
    # ========================================
    w1 := $5
    w4 := $0x12345678
    w3 := $0x0F0F0F0F          # Mask
    # Workaround: w4 & w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 & b.4                    # w4 = 0x02040608

    w4 =:  temp_storage
    w3 := $0x02040608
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
