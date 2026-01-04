# Build:
```bash
cmake -B build && cmake --build build
```

# Usage:
- **Запуск компилятора:** 
    ```bash
    ./build/bin/compiler <program.txt> [path/to/result.bin]
    ```
    *Например:*
    ```bash
    ./build/bin/compiler common/examples/src/task1.txt
    ```
- **Запуск VM:** 
    ```bash
    ./build/bin/vm <program.bin> [--no-jit]
    ```
    *Например:*
    ```bash
    ./build/bin/vm common/examples/bin/task1.bin
    ```


# Test:
```bash
cd build && ctest
```

# Bytecode Standart
[Описание стандарта байткода](common/docs/BYTECODE.md)

