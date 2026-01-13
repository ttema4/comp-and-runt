; ============================================================
; COMPILED UNIT: task1.txt
; MAGIC: "PROG" | ENTRY: 0 (main) | FUNCS: 2
; ============================================================

; ------------------------------------------------------------
; FUNCTION 0: main (ID: 0)
; ARGS: 0 | LOCALS: 0 | SIZE: 14 bytes
; ------------------------------------------------------------
0000: LOAD_CONST 3          ; print(factorial(3)) -> Arg 3
0009: CALL 1                ; call factorial (ID 1)
0012: PRINT                 ; print(...)
0013: HALT                  ; End of program

; ------------------------------------------------------------
; FUNCTION 1: factorial (ID: 1)
; ARGS: 1 | LOCALS: 1 (n) | SIZE: 49 bytes
; ------------------------------------------------------------
; --- IF BLOCK (n <= 1) ---
0000: LOAD_VAR 0            ; if (n <= 1) -> load n
0003: LOAD_CONST 1          ; load 1
0012: CMP_LE                ; check n <= 1
0013: JZ +10                ; Jump to Else (Addr 28) if false

; --- THEN BLOCK (return 1) ---
0018: LOAD_CONST 1          ; return 1
0027: RET                   ; return

; --- ELSE BLOCK (Recursion) ---
; Label: RECURSION (Addr 28)
0028: LOAD_VAR 0            ; load n (for multiplication)
0031: LOAD_VAR 0            ; load n (for subtraction)
0034: LOAD_CONST 1          ; load 1
0043: SUB                   ; n - 1
0044: CALL 1                ; factorial(n - 1)
0047: MUL                   ; n * factorial(...)
0048: RET                   ; return result