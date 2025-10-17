# ND-500 Test Header
# Common prologue for all test files
# This should be included at the start of each test

.data
# Test data section - variables used by tests
test_var_0:     .word 100        # General purpose test variable
test_var_1:     .word 50         # Second test variable
test_var_2:     .word -10        # Negative value for testing
test_var_3:     .word 0xFF       # Bit pattern for logical tests
test_result:    .word 0          # Result storage
error_code:     .word 0          # Stores test number that failed

.text
# Test entry point
_start:
    # ========================================
    # Initialize MMU and Enable BP
    # ========================================
    # IMPORTANT: BP instruction requires MMU setup
    # Set bit 15 (BP Enable) and bit 0 (MMU Enable) in MCR
    w1 := $0x8001                 # 0x8001 = BP Enable + MMU Enable
    w1 =: MCR                     # Write to MMU Control Register

    # ========================================
    # Install BP Trap Handler
    # ========================================
    # BP instruction will trap to this handler
    # Handler address must be at trap vector 0x10
    w1 := $_bp_handler            # Get handler address
    w1 =: 0x10                    # Install at BP trap vector

    # ========================================
    # Initialize Base Register
    # ========================================
    # b register is used for b.offset addressing mode
    b := $_start

    # ========================================
    # Initialize Test Registers
    # ========================================
    w1 := $0                      # w1 = 0 (will hold test numbers)
    w2 := $0                      # w2 = 0 (general purpose)
    w3 := $0                      # w3 = 0 (general purpose)
    w4 := $0                      # w4 = 0 (result register)

    # ========================================
    # Begin Tests
    # ========================================
    # Tests follow this header
