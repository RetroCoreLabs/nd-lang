; ND-500 Operand Byte Generation Test
; This file tests all major addressing modes
; Assemble with working ND-500 assembler and compare hex output

.text
_test:
    ; Test 1: Local addressing with byte displacement
    w1 := b.20
    
    ; Test 2: Local addressing with larger displacement
    w2 := b.100
    
    ; Test 3: Record addressing
    w3 := r.40
    
    ; Test 4: Constant operand
    w4 := $42
    
    ; Test 5: Register operand
    w1 := r2
    
    ; Test 6: Two operands - constant to local
    w move $8,b.16
    
    ; Test 7: Short displacement
    w1 := b.4
    
    ret

