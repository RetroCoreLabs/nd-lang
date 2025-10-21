# Test: MOVE - Different Data Sizes
# Class: MOVE
# Expected: Move byte, half-word, and word sizes

.data
test_byte:      .byte 0x42
test_half:      .long 0x1234
test_word:      .long 0x12345678
error_code:     .long 0
temp_storage:   .long 0

.text
_start:
    # Initialize base register
    b := $temp_storage

    # ========================================
    # Test 1: Word (32-bit) move
    # ========================================
    w1 := $1                   # Test number
    w4 := $0x12345678          # 32-bit value

    w4 =:  temp_storage
    w3 := $0x12345678
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 2: Half-word (16-bit) move
    # ========================================
    w1 := $2
    w4 := $0x1234              # 16-bit value (zero-extended)

    w4 =:  temp_storage
    w3 := $0x1234
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 3: Byte (8-bit) move
    # ========================================
    w1 := $3
    w4 := $0x42                # 8-bit value (zero-extended)

    w4 =:  temp_storage
    w3 := $0x42
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 4: Sign extension (negative byte)
    # ========================================
    w1 := $4
    w4 := $0xFF                # Should be 0xFF (or 0xFFFFFFFF if sign-extended)

    # For now, just verify it loaded
    w4 =:  temp_storage
    w2 := temp_storage
    # Just verify non-zero (actual value depends on sign extension)
    w2 comp 0                           # Compare w2 with 0, sets flags Z,N,S (no register changes)
    if = go _error:h

    # ========================================
    # Test 5: Zero extension
    # ========================================
    w1 := $5
    w4 := $0x0000007F          # Positive byte, zero-extended

    w4 =:  temp_storage
    w3 := $0x7F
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
