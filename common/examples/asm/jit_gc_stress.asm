; ============================================================
; TEST: JIT GC Stress (Fixed Offsets)
; ============================================================

; ------------------------------------------------------------
; FUNCTION 0: main (ID: 0)
; ARGS: 0 | LOCALS: 1
; ------------------------------------------------------------
0000: LOAD_CONST 0      ; 9 bytes
0009: STORE_VAR 0       ; 3 bytes -> 12

; Label: LOOP (Addr 12)
0012: LOAD_VAR 0        ; 3 bytes -> 15
0015: LOAD_CONST 1000   ; 9 bytes -> 24
0024: CMP_LT            ; 1 byte  -> 25
0025: JZ 45             ; 5 bytes -> 30. Target: 30 + 45 = 75 (END)

0030: LOAD_CONST 1      ; 9 bytes -> 39
0039: LOAD_CONST 2      ; 9 bytes -> 48
0048: NEW_ARR_LIT 2     ; 5 bytes -> 53 (u32 arg)
0053: POP               ; 1 byte  -> 54

0054: LOAD_VAR 0        ; 3 bytes -> 57
0057: LOAD_CONST 1      ; 9 bytes -> 66
0066: ADD               ; 1 byte  -> 67
0067: STORE_VAR 0       ; 3 bytes -> 70

0070: JMP -63           ; 5 bytes -> 75. Target: 75 - 63 = 12 (LOOP)

; Label: END (Addr 75)
0075: LOAD_CONST 999    ; 9 bytes -> 84
0084: PRINT             ; 1 byte  -> 85
0085: HALT              ; 1 byte  -> 86
