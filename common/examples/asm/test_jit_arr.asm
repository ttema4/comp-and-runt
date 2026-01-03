; ============================================================
; TEST: JIT Array Allocation
; ============================================================

; ------------------------------------------------------------
; FUNCTION 0: main (ID: 0)
; ARGS: 0 | LOCALS: 1
; ------------------------------------------------------------
0000: LOAD_CONST 42
0009: LOAD_CONST 100
0018: NEW_ARR_LIT 2         ; [42, 100]
0019: STORE_VAR 0           ; arr = ...

0022: LOAD_VAR 0
0025: LOAD_CONST 0
0034: GET_EL
0035: PRINT                 ; Should print 42

0036: LOAD_VAR 0
0039: LOAD_CONST 1
0048: GET_EL
0049: PRINT                 ; Should print 100

0050: HALT
