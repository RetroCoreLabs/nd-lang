# Test: LOGICAL - OR Operations
# Class: LOGICAL
# Expected: Bitwise OR operations

.data
error_code:     .long 0
temp_storage:   .long 0

.text
_start:
    # Initialize base register
    b := $temp_storage

    # ========================================
    # Test 1: OR with zero
    # ========================================
    w1 := $1                   # Test number
    w4 := $0x12345678
    w3 := $0
    # Workaround: w4 ! w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 ! b.4                    # w4 = 0x12345678

    w4 =:  temp_storage
    w3 := $0x12345678
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0
    if >< go _error:h

    # ========================================
    # Test 2: OR with all bits set
    # ========================================
    w1 := $2
    w4 := $0x12345678
    w3 := $0xFFFFFFFF
    # Workaround: w4 ! w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 ! b.4                    # w4 = 0xFFFFFFFF

    w4 =:  temp_storage
    w3 := $0xFFFFFFFF
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0
    if >< go _error:h

    # ========================================
    # Test 3: OR identical values
    # ========================================
    w1 := $3
    w4 := $0xAAAAAAAA
    w3 := $0xAAAAAAAA
    # Workaround: w4 ! w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 ! b.4                    # w4 = 0xAAAAAAAA

    w4 =:  temp_storage
    w3 := $0xAAAAAAAA
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0
    if >< go _error:h

    # ========================================
    # Test 4: OR complementary values
    # ========================================
    w1 := $4
    w4 := $0xAAAAAAAA          # 10101010...
    w3 := $0x55555555          # 01010101...
    # Workaround: w4 ! w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 ! b.4                    # w4 = 0xFFFFFFFF (all bits set)

    w4 =:  temp_storage
    w3 := $0xFFFFFFFF
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0
    if >< go _error:h

    # ========================================
    # Test 5: OR for bit setting
    # ========================================
    w1 := $5
    w4 := $0x12340000
    w3 := $0x00005678
    # Workaround: w4 ! w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 ! b.4                    # w4 = 0x12345678

    w4 =:  temp_storage
    w3 := $0x12345678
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
