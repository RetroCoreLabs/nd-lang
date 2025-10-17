# ND-500 Test Footer
# Common epilogue for all test files
# This should be included at the end of each test

    # ========================================
    # All tests passed!
    # ========================================

_success:
    # All tests completed successfully
    w1 := $0                      # Set success code (0 = success)
    w1 =: error_code              # Store success code
    bp                             # Emulator hookpoint: tests passed
    # If emulator not present, fall through to return
    ret                            # Return to caller

# ========================================
# Error Handler
# ========================================
# This handler is called when a test fails
# w1 contains the test number that failed

_error:
    # Test failed - w1 contains test number
    w1 =: error_code              # Store failing test number to memory
    bp                             # Emulator hookpoint: test failed
    # Emulator should read error_code to identify which test failed
    # If emulator not present, fall through to infinite loop
    go _error:h                    # Infinite loop (hang on error)

# ========================================
# BP Trap Handler
# ========================================
# This handler is installed at trap vector 0x10
# It is called when the BP instruction executes
# The emulator will intercept this and inspect CPU state
_bp_handler:
    rtt                            # Return from trap (continue execution)

# ========================================
# End of test file
# ========================================
