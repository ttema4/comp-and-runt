; ============================================================
; COMPILED UNIT: task2.txt
; MAGIC: "PROG" | ENTRY: 0 (main) | FUNCS: 2
; ============================================================

; ------------------------------------------------------------
; FUNCTION 0: main (ID: 0)
; ARGS: 0 | LOCALS: 3 (0:size, 1:arr, 2:i) | SIZE: 146 bytes
; ------------------------------------------------------------
0000: LOAD_CONST 7          ; int size = 7
0009: STORE_VAR 0           ;

; --- ARRAY INITIALIZATION ---
0012: LOAD_CONST 64         ; [64, 34, ... 90]
0021: LOAD_CONST 34         ;
0030: LOAD_CONST 25         ;
0039: LOAD_CONST 12         ;
0048: LOAD_CONST 22         ;
0057: LOAD_CONST 11         ;
0066: LOAD_CONST 90         ;
0075: NEW_ARR_LIT 7         ; Create array from stack
0080: STORE_VAR 1           ; arr = ...

; --- CALL SORT ---
0083: LOAD_VAR 1            ; Arg 0: arr
0086: LOAD_VAR 0            ; Arg 1: size
0089: CALL 1                ; recursiveBubbleSort(arr, size)

; --- PRINT LOOP ---
0092: LOAD_CONST 0          ; for (int i = 0...
0101: STORE_VAR 2           ; i = 0

; Label: LOOP_START (Addr 104)
0104: LOAD_VAR 2            ; i
0107: LOAD_VAR 0            ; size
0110: CMP_LT                ; i < size
0111: JZ +20                ; Jump to HALT (Addr 136)

; Body
0116: LOAD_VAR 1            ; arr
0119: LOAD_VAR 2            ; i
0122: GET_EL                ; arr[i]
0123: PRINT                 ; print(...)

; Increment
0124: LOAD_VAR 2            ; i
0127: LOAD_CONST 1          ; 1
0136: ADD                   ; i + 1
0137: STORE_VAR 2           ; i = ...

0140: JMP -41               ; Jump to LOOP_START (Addr 104)
0145: HALT                  ; End of program


; ------------------------------------------------------------
; FUNCTION 1: recursiveBubbleSort (ID: 1)
; ARGS: 2 | LOCALS: 4 (0:A, 1:n, 2:i, 3:temp) | SIZE: 178 bytes
; ------------------------------------------------------------
; --- BASE CASE ---
0000: LOAD_VAR 1            ; if (n <= 1)
0003: LOAD_CONST 1          ;
0012: CMP_LE                ;
0013: JZ +1                 ; Jump to Loop Init (Addr 19) if false
0018: RET                   ; return

; --- LOOP INIT ---
0019: LOAD_CONST 0          ; int i = 0
0028: STORE_VAR 2           ;

; Label: SORT_LOOP (Addr 31)
0031: LOAD_VAR 2            ; i
0034: LOAD_VAR 1            ; n
0037: LOAD_CONST 1          ;
0046: SUB                   ; n - 1
0047: CMP_LT                ; i < n - 1
0048: JZ +105               ; Exit Loop -> Recurse (Addr 158)

; --- COMPARE A[i] > A[i+1] ---
0053: LOAD_VAR 0            ; A
0056: LOAD_VAR 2            ; i
0059: GET_EL                ; A[i]
0060: LOAD_VAR 0            ; A
0063: LOAD_VAR 2            ; i
0066: LOAD_CONST 1          ;
0075: ADD                   ; i + 1
0076: GET_EL                ; A[i+1]
0077: CMP_GT                ; >
0078: JZ +54                ; Skip Swap -> Increment (Addr 137)

; --- SWAP BODY ---
0083: LOAD_VAR 0            ; A
0086: LOAD_VAR 2            ; i
0089: GET_EL                ; A[i]
0090: STORE_VAR 3           ; temp = ...

0093: LOAD_VAR 0            ; A
0096: LOAD_VAR 2            ; i (dest idx)
0099: LOAD_VAR 0            ; A
0102: LOAD_VAR 2            ;
0105: LOAD_CONST 1          ;
0114: ADD                   ; i + 1 (src idx)
0115: GET_EL                ; val A[i+1]
0116: SET_EL                ; A[i] = val

0117: LOAD_VAR 0            ; A
0120: LOAD_VAR 2            ;
0123: LOAD_CONST 1          ;
0132: ADD                   ; i + 1 (dest idx)
0133: LOAD_VAR 3            ; temp
0136: SET_EL                ; A[i+1] = temp

; --- INCREMENT ---
0137: LOAD_VAR 2            ; i
0140: LOAD_CONST 1          ;
0149: ADD                   ;
0150: STORE_VAR 2           ; i++
0153: JMP -127              ; Jump to SORT_LOOP (Addr 31)

; --- RECURSION ---
0158: LOAD_VAR 0            ; A
0161: LOAD_VAR 1            ; n
0164: LOAD_CONST 1          ;
0173: SUB                   ; n - 1
0174: CALL 1                ; recursiveBubbleSort(...)
0177: RET                   ; return