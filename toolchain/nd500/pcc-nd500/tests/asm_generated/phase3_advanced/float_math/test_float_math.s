# ND-500 FLOAT_MATH Instructions Test

.data
test_var_0:     .long 100
temp_storage:   .long 0
error_code:     .long 0

.text

_start:
    b := $test_var_0
    w1 := $1
    w2 := $42

_success:
    w1 := $0
    w1 =: error_code
    bp                                  # Breakpoint (no register changes)
    ret                                 # Return (no register changes)

_error:
    w1 =: error_code
    bp                                  # Breakpoint (no register changes)
    go _error:h
