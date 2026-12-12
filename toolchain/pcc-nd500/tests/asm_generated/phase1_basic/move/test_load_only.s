# Test: MOVE - Load constants only (no comparisons)
# Class: MOVE
# Expected: Successfully load immediate constants

.data
result:         .long 0
error_code:     .long 0

.text
_start:
    b := $result                # b = &result (base register points to data)

    # Load various constants
    w2 := $42                   # w2 = 42 (0x2A)
    w3 := $100                  # w3 = 100 (0x64)
    w4 := $0xFF                 # w4 = 255 (0xFF)

    # Store final value for inspection
    w1 := $999                  # w1 = 999 (0x3E7)
    w1 =: result                # [result] = 999, w1 unchanged
    w1 := $0                    # w1 = 0 (success code)
    w1 =: error_code            # [error_code] = 0, w1 unchanged
    bp                                  # Execute instruction
    ret                                 # Execute instruction

_error:
    w1 =: error_code            # [error_code] = w1 (test number), w1 unchanged
    bp                                  # Execute instruction
    go _error:h                 # Infinite loop
