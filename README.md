# ВАЖНО 
1. У нас есть неявное преобразования int -> long (обртаное неопределено - UB - звонок вашей бабушке)

# Build:
```bash
cmake -B build && cmake --build build
```

# Usage:
- **Запуск VM:** 
    ```bash
    ./build/bin/VM [--no-jit] <program.bin>
    ```
    *Например:*
    ```bash
    ./build/bin/VM bin-codes/task1.bin
    ```


# Test:
```bash
cd build && ctest
```
