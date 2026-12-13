# Test: LOGICAL - Combined Operations
# Class: LOGICAL
# Expected: Complex logical expressions

.data
error_code:     .long 0
temp_storage:   .long 0

.text
_start:
    # Initialize base register
    b := $temp_storage

    # ========================================
    # Test 1: AND followed by OR
    # ========================================
    w1 := $1                   # Test number
    w4 := $0xFF00FF00
    w3 := $0x0F0F0F0F
    # Workaround: w4 & w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 & b.4                    # w4 = 0x0F000F00
    w3 := $0x00FF00FF
    # Workaround: w4 ! w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 ! b.4                    # w4 = 0x0FFF0FFF

    w4 =:  temp_storage
    w3 := $0x0FFF0FFF
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0
    if >< go _error:h

    # ========================================
    # Test 2: OR followed by AND
    # ========================================
    w1 := $2
    w4 := $0x12340000
    w3 := $0x00005678
    # Workaround: w4 ! w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 ! b.4                    # w4 = 0x12345678
    w3 := $0xFFFF0000
    # Workaround: w4 & w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 & b.4                    # w4 = 0x12340000

    w4 =:  temp_storage
    w3 := $0x12340000
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0
    if >< go _error:h

    # ========================================
    # Test 3: XOR followed by AND
    # ========================================
    w1 := $3
    w4 := $0xAAAAAAAA
    w3 := $0x55555555
    # Workaround: w4 ^ w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 ^ b.4                    # w4 = 0xFFFFFFFF
    w3 := $0x0000FFFF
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
    # Test 4: Bit field extraction (AND mask)
    # ========================================
    w1 := $4
    w4 := $0x12345678
    w3 := $0x00FF0000          # Extract byte 2
    # Workaround: w4 & w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 & b.4                    # w4 = 0x00340000

    w4 =:  temp_storage
    w3 := $0x00340000
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0
    if >< go _error:h

    # ========================================
    # Test 5: Bit field setting (OR mask)
    # ========================================
    w1 := $5
    w4 := $0x12005678
    w3 := $0x00340000          # Set byte 2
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
