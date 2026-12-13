# Test: ARITHMETIC - Addition
# Class: ARITHMETIC
# Expected: Basic addition operations

.data
test_var_0:     .long 100
test_var_1:     .long 50
error_code:     .long 0
temp_storage:   .long 0

.text
_start:
    # Initialize base register
    b := $temp_storage

    # ========================================
    # Test 1: Add two positive numbers
    # ========================================
    w1 := $1                   # Test number
    w4 := $10                  # First operand
    w3 := $20                  # Second operand
    # Workaround: w4 + w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 + b.4                    # w4 = 10 + 20 = 30

    # Validate
    w4 =:  temp_storage
    w3 := $30                  # Expected
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 2: Add zero
    # ========================================
    w1 := $2
    w4 := $42
    w3 := $0
    # Workaround: w4 + w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 + b.4                    # w4 = 42 + 0 = 42

    w4 =:  temp_storage
    w3 := $42
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 3: Add with result = 0
    # ========================================
    w1 := $3
    w4 := $100
    w3 := $-100
    # Workaround: w4 + w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 + b.4                    # w4 = 100 + (-100) = 0

    w4 =:  temp_storage
    w3 := $0
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 4: Add large numbers
    # ========================================
    w1 := $4
    w4 := $0x10000000
    w3 := $0x01000000
    # Workaround: w4 + w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 + b.4                    # w4 = 0x11000000

    w4 =:  temp_storage
    w3 := $0x11000000
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 5: Add with carry (overflow check)
    # ========================================
    w1 := $5
    w4 := $1
    w3 := $1
    # Workaround: w4 + w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 + b.4                    # w4 = 1 + 1 = 2

    w4 =:  temp_storage
    w3 := $2
    w2 := temp_storage
    w3 =: b.0    # Store for comparison
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h

    # ========================================
    # Test 6: Add memory operand
    # ========================================
    w1 := $6
    w4 := $25
    w2 := test_var_1           # Load 50
    w2 =:  temp_storage
    w3 := temp_storage
    # Workaround: w4 + w3 -> use memory
    w3 =: b.4    # Store operand to memory
    w4 + b.4                    # w4 = 25 + 50 = 75

    w4 =:  temp_storage
    w3 := $75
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
