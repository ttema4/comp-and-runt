; ============================================================
; COMPILED UNIT: task3.txt
; MAGIC: "PROG" | ENTRY: 0 (main) | FUNCS: 2
; ============================================================

; ------------------------------------------------------------
; FUNCTION 0: main (ID: 0)
; ARGS: 0 | LOCALS: 2 (0:result, 1:i) | SIZE: 70 bytes
; ------------------------------------------------------------
0000: LOAD_CONST 10000      ; 10000
0009: CALL 1                ; sieveOfEratosthenes(...)
0012: STORE_VAR 0           ; result = ...

0015: LOAD_CONST 0          ; int i = 0
0024: STORE_VAR 1           ;

; Label: PRINT_LOOP (Addr 27)
0027: LOAD_VAR 1            ; i
0030: LOAD_VAR 0            ; result
0033: LEN                   ; len(result)
0034: CMP_LT                ; i < len
0035: JZ +20                ; Break -> HALT (Addr 60)

0040: LOAD_VAR 0            ; result
0043: LOAD_VAR 1            ; i
0046: GET_EL                ; result[i]
0047: PRINT                 ; print

0048: LOAD_VAR 1            ; i
0051: LOAD_CONST 1          ;
0060: ADD                   ;
0061: STORE_VAR 1           ; i++

0064: JMP -42               ; Jump to PRINT_LOOP
0069: HALT                  ;

; ------------------------------------------------------------
; FUNCTION 1: sieveOfEratosthenes (ID: 1)
; ARGS: 1 | LOCALS: 7 (0:n, 1:isPrime, 2:i, 3:j, 4:ans, 5:idx, 6:primes)
; SIZE: 474 bytes
; ------------------------------------------------------------
; --- ALLOCATION ---
0000: LOAD_VAR 0            ; n
0003: LOAD_CONST 1          ;
0012: ADD                   ; n + 1
0013: NEW_ARR               ; new bool[n+1]
0014: STORE_VAR 1           ; isPrime = ...

; --- FILL TRUE LOOP ---
0017: LOAD_CONST 0          ; int i = 0
0026: STORE_VAR 2           ;

; Label: FILL_LOOP (Addr 29)
0029: LOAD_VAR 2            ; i
0032: LOAD_VAR 0            ; n
0035: CMP_LT                ; i < n
0036: JZ +26                ; Break -> Manual Set (Addr 67)

0041: LOAD_VAR 1            ; isPrime
0044: LOAD_VAR 2            ; i
0047: LOAD_CONST 1          ; true
0056: SET_EL                ; isPrime[i] = true

0057: LOAD_VAR 2            ; i
0060: LOAD_CONST 1          ;
0069: ADD                   ;
0070: STORE_VAR 2           ; i++
0073: JMP -49               ; Jump to FILL_LOOP

; --- MANUAL SET FALSE ---
0078: LOAD_VAR 1            ; isPrime
0081: LOAD_CONST 0          ; index 0
0090: LOAD_CONST 0          ; false
0099: SET_EL                ; isPrime[0] = false

0100: LOAD_VAR 1            ; isPrime
0103: LOAD_CONST 1          ; index 1
0112: LOAD_CONST 0          ; false
0121: SET_EL                ; isPrime[1] = false

; --- OUTER SIEVE LOOP ---
0122: LOAD_CONST 2          ; int i = 2
0131: STORE_VAR 2           ;

; Label: OUTER_LOOP (Addr 134)
0134: LOAD_VAR 2            ; i
0137: LOAD_VAR 0            ; n
0140: SQRT                  ; sqrt(n)
0141: CMP_LE                ; i <= ...
0142: JZ +90                ; Break -> Count Loop (Addr 237)

0147: LOAD_VAR 1            ; isPrime
0150: LOAD_VAR 2            ; i
0153: GET_EL                ;
0154: LOAD_CONST 1          ; true
0163: CMP_EQ                ;
0164: JZ +59                ; Skip -> Inc Outer (Addr 228)

; --- INNER LOOP ---
0169: LOAD_VAR 2            ; i
0172: LOAD_VAR 2            ; i
0175: MUL                   ; i * i
0176: STORE_VAR 3           ; j = ...

; Label: INNER_LOOP (Addr 179)
0179: LOAD_VAR 3            ; j
0182: LOAD_VAR 0            ; n
0185: CMP_LT                ; j < n
0186: JZ +37                ; Break Inner -> Inc Outer (Addr 228)

0191: LOAD_VAR 1            ; isPrime
0194: LOAD_VAR 3            ; j
0197: LOAD_CONST 0          ; false
0206: SET_EL                ; isPrime[j] = false

0207: LOAD_VAR 3            ; j
0210: LOAD_VAR 2            ; i
0213: ADD                   ;
0214: STORE_VAR 3           ; j += i
0217: JMP -43               ; Jump to INNER_LOOP

; --- OUTER INC ---
0228: LOAD_VAR 2            ; i
0231: LOAD_CONST 1          ;
0240: ADD                   ;
0241: STORE_VAR 2           ; i++
0244: JMP -115              ; Jump to OUTER_LOOP

; --- COUNT PRIMES ---
0249: LOAD_CONST 0          ; ans_size = 0
0258: STORE_VAR 4           ;
0261: LOAD_CONST 0          ; i = 0
0270: STORE_VAR 2           ;

; Label: COUNT_LOOP (Addr 273)
0273: LOAD_VAR 2            ; i
0276: LOAD_VAR 0            ; n
0279: CMP_LE                ; i <= n
0280: JZ +45                ; Break -> Alloc (Addr 330)

0285: LOAD_VAR 1            ; isPrime
0288: LOAD_VAR 2            ; i
0291: GET_EL                ;
0292: LOAD_CONST 1          ;
0301: CMP_EQ                ;
0302: JZ +14                ; Skip -> Inc Count (Addr 321)

0307: LOAD_VAR 4            ; ans_size
0310: LOAD_CONST 1          ;
0319: ADD                   ;
0320: STORE_VAR 4           ; ans_size++

0323: LOAD_VAR 2            ; i
0326: LOAD_CONST 1          ;
0335: ADD                   ;
0336: STORE_VAR 2           ; i++
0339: JMP -71               ; Jump to COUNT_LOOP

; --- ALLOC PRIMES ARRAY ---
0344: LOAD_CONST 0          ; int primes_index = 0
0353: STORE_VAR 5           ;
0356: LOAD_VAR 4            ; ans_size
0359: NEW_ARR               ; new int[...]
0360: STORE_VAR 6           ; primes = ...

; --- FILL PRIMES LOOP ---
0363: LOAD_CONST 2          ; i = 2
0372: STORE_VAR 2           ;

; Label: FILL_FINAL (Addr 375)
0375: LOAD_VAR 2            ; i
0378: LOAD_VAR 0            ; n
0381: CMP_LT                ; i < n
0382: JZ +71                ; Break -> Ret (Addr 458)

0387: LOAD_VAR 1            ; isPrime
0390: LOAD_VAR 2            ; i
0393: GET_EL                ;
0394: LOAD_CONST 1          ;
0403: CMP_EQ                ;
0404: JZ +40                ; Skip -> Inc Final (Addr 449)

0409: LOAD_VAR 6            ; primes
0412: LOAD_VAR 5            ; idx
0415: LOAD_VAR 2            ; i
0418: SET_EL                ; primes[idx] = i

0419: LOAD_VAR 5            ; idx
0422: LOAD_CONST 1          ;
0431: ADD                   ;
0432: STORE_VAR 5           ; idx++

0449: LOAD_VAR 2            ; i
0452: LOAD_CONST 1          ;
0461: ADD                   ;
0462: STORE_VAR 2           ; i++
0465: JMP -95               ; Jump to FILL_FINAL

; --- RETURN ---
0470: LOAD_VAR 6            ; primes
0473: RET                   ; return