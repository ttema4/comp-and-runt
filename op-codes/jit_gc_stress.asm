; ============================================================
; TEST: JIT GC Stress
; ============================================================

; ------------------------------------------------------------
; FUNCTION 0: main (ID: 0)
; ARGS: 0 | LOCALS: 1
; ------------------------------------------------------------
0000: LOAD_CONST 0
0009: STORE_VAR 0           ; i = 0

; Label: LOOP (Addr 12)
0012: LOAD_VAR 0
0015: LOAD_CONST 1000
0024: CMP_LT
0025: JZ +38                ; Jump to END (Addr 63)

0030: LOAD_CONST 1
0039: LOAD_CONST 2
0048: NEW_ARR_LIT 2         ; [1, 2]
0049: POP                   ; Garbage

0050: LOAD_VAR 0
0053: LOAD_CONST 1
0062: ADD
0063: STORE_VAR 0           ; i++

0066: JMP -54               ; Jump to LOOP (Addr 12)

; Label: END (Addr 71)
0071: LOAD_CONST 999
0080: PRINT                 ; Print 999 to signal success
0081: HALT
