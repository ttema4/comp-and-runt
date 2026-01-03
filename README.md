# Build:
```bash
cmake -B build && cmake --build build
```

# Usage:
- **Запуск VM:** 
    ```bash
    ./build/bin/vm [--no-jit] <program.bin>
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

