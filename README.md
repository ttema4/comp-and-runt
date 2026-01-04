# Build:
```bash
cmake -B build && cmake --build build
```

# Usage:
Бинарные файлы `runt-compiler` и `runt-vm` создаются в корне проекта.

- **Компиляция:** 
    ```bash
    ./runt-compiler <path/to/program.txt> [path/to/result.bin]
    ```
    *Например:*
    ```bash
    ./runt-compiler programs/task1.txt
    ```
    *Создаст файл `programs/task1.bin` рядом с исходником.*

- **Запуск:** 
    ```bash
    ./runt-vm <path/to/program.bin> [--no-jit]
    ```
    *Например:*
    ```bash
    ./runt-vm programs/task1.bin
    ```
    *Выполнится программа `programs/task1.bin` с JIT-оптимизациями.*

# Test:
```bash
ctest --test-dir build
```

# Bytecode Standart:
[Описание стандарта байткода](common/docs/BYTECODE.md)

