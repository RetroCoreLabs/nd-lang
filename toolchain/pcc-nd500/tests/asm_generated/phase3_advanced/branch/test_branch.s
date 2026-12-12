# ND-500 BRANCH Instructions Test
# Tests branch and jump operations

.data
test_var_0:     .long 100
temp_storage:   .long 0
error_code:     .long 0

.text

_start:
    # Initialize base register
    b := $test_var_0

    # Test 1: Unconditional jump
    w1 := $1
    go _next:h

_bad:
    # Should not reach here
    w1 := $99
    go _error:h

_next:
    # Test 2: Conditional branch (equality)
    w1 := $2
    w2 := $42
    w3 := $42
    w3 =: b.0
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _error:h        # Should NOT branch (values equal)

    # Test 3: Conditional branch (inequality)
    w1 := $3
    w2 := $10
    w3 := $20
    w3 =: b.0
    w2 comp b.0                         # Compare w2 with [b+0], sets flags Z,N,S (no register changes)
    if >< go _next2:h        # Should branch (values not equal)
    go _error:h              # Should not reach

_next2:
    # NOTE: Many branch instructions crash assembler or have unknown syntax
    # FIXME: jumpg, jumpl, jumpe - crash assembler
    # FIXME: loopi, loopd, loop - crash assembler
    # FIXME: ifstgo, if-stgo - crash assembler

_success:
    w1 := $0
    w1 =: error_code
    bp                                  # Breakpoint (no register changes)
    ret                                 # Return (no register changes)

_error:
    w1 =: error_code
    bp                                  # Breakpoint (no register changes)
    go _error:h
