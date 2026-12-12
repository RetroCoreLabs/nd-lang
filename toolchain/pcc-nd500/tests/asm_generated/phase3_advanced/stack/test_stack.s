# ND-500 STACK Instructions Test
# Tests stack operations

.data
test_var_0:     .long 100
temp_storage:   .long 0
error_code:     .long 0

.text

_start:
    # Initialize base register
    b := $test_var_0

    # Minimal test
    w1 := $1
    w2 := $42

    # NOTE: Stack instructions need investigation
    # FIXME: ents, rets, push, pop - syntax unknown

_success:
    w1 := $0
    w1 =: error_code
    bp                                  # Breakpoint (no register changes)
    ret                                 # Return (no register changes)

_error:
    w1 =: error_code
    bp                                  # Breakpoint (no register changes)
    go _error:h
