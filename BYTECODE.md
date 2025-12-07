# Bytecode Standard Specification v2.0 (Final MVP)

## 1. Архитектура VM
* **Стек:** Состоит из 64-битных слотов (`int64_t`).
* **Типизация:** * Каждый слот имеет скрытый тег: `is_ref` (bool).
    * `0` (False) = Примитив (Int, Long, Bool, Char).
    * `1` (True) = Ссылка (Array Pointer) для GC.
* **Endianness:** Little-Endian.

## 2. Структура бинарного файла (.bin)

### Header (12 bytes)
| Offset | Type | Name | Value / Description |
| :--- | :--- | :--- | :--- |
| 0 | u32 | `MAGIC` | `0x50524F47` ("PROG") |
| 4 | u32 | `ENTRY_POINT`| Индекс функции `main` в таблице функций |
| 8 | u32 | `FUNC_COUNT` | Количество функций в файле |

### Function Table
Идет сразу после хедера. Повторяется `FUNC_COUNT` раз.

| Field | Type | Description |
| :--- | :--- | :--- |
| `ID` | u16 | Уникальный номер функции |
| `ARGS_COUNT` | u8 | Количество аргументов |
| `LOCALS_COUNT`| u16 | Общее кол-во локальных переменных (args + locals) |
| `CODE_SIZE` | u32 | Размер байткода в байтах |
| `BYTECODE` | u8[] | Массив инструкций |

*(Имена функций вырезаны для простоты парсинга, дебаг по ID)*

---

## 3. Набор инструкций (Instruction Set)

Всего 26 опкодов.

### Работа со стеком и данными
| Hex | Mnemonic | Operands | Stack (Before -> After) | Description |
| :--- | :--- | :--- | :--- | :--- |
| `0x00` | `HALT` | - | - | Остановка программы. |
| `0x01` | `LOAD_CONST` | `val` (i64) | `-> [val]` | Грузит 64-бит число/bool. Tag=0. |
| `0x02` | `LOAD_VAR` | `idx` (u16) | `-> [val]` | Копирует переменную на стек. |
| `0x03` | `STORE_VAR` | `idx` (u16) | `[val] ->` | Сохраняет верхушку в переменную. |
| `0x04` | `POP` | - | `[val] ->` | Удаляет верхушку (для выражений-инструкций). |

### Арифметика (Tag=0 only)
| Hex | Mnemonic | Operands | Stack | Description |
| :--- | :--- | :--- | :--- | :--- |
| `0x10` | `ADD` | - | `[a, b] -> [a+b]` | Сложение. |
| `0x11` | `SUB` | - | `[a, b] -> [a-b]` | Вычитание. |
| `0x12` | `MUL` | - | `[a, b] -> [a*b]` | Умножение. |
| `0x13` | `DIV` | - | `[a, b] -> [a/b]` | Деление. Trap if 0. |
| `0x14` | `MOD` | - | `[a, b] -> [a%b]` | Остаток. Trap if 0. |

### Сравнение (Result is 0 or 1, Tag=0)
| Hex | Mnemonic | Operands | Stack | Description |
| :--- | :--- | :--- | :--- | :--- |
| `0x20` | `CMP_EQ` | - | `[a, b] -> [res]` | `a == b` |
| `0x21` | `CMP_NE` | - | `[a, b] -> [res]` | `a != b` |
| `0x22` | `CMP_LT` | - | `[a, b] -> [res]` | `a < b` |
| `0x23` | `CMP_LE` | - | `[a, b] -> [res]` | `a <= b` |
| `0x24` | `CMP_GT` | - | `[a, b] -> [res]` | `a > b` |
| `0x25` | `CMP_GE` | - | `[a, b] -> [res]` | `a >= b` |

### Управление потоком
| Hex | Mnemonic | Operands | Stack | Description |
| :--- | :--- | :--- | :--- | :--- |
| `0x30` | `JMP` | `offset` (i32)| - | Безусловный прыжок (`IP += offset`). |
| `0x31` | `JZ` | `offset` (i32)| `[val] ->` | Прыжок, если `val == 0`. |
| `0x32` | `CALL` | `f_id` (u16) | `[args] -> [ret]` | Вызов функции. |
| `0x33` | `RET` | - | `[ret] ->` | Возврат из функции. |

### Массивы (Heap Interactions)
| Hex | Mnemonic | Operands | Stack | Description |
| :--- | :--- | :--- | :--- | :--- |
| `0x40` | `NEW_ARR` | - | `[size] -> [ref]` | Создать массив нулей. Tag=1. |
| `0x41` | `NEW_ARR_LIT`| `cnt` (u32) | `[v1..vN] -> [ref]`| Создать массив из значений на стеке. |
| `0x42` | `GET_EL` | - | `[ref, idx] -> [val]` | Чтение `arr[idx]`. |
| `0x43` | `SET_EL` | - | `[ref, idx, val] ->`| Запись `arr[idx] = val`. |

### Нативные вызовы
| Hex | Mnemonic | Operands | Stack | Description |
| :--- | :--- | :--- | :--- | :--- |
| `0x50` | `PRINT` | - | `[val] ->` | Печать в stdout. |
| `0x51` | `LEN` | - | `[ref] -> [len]` | Длина массива. |
| `0x52` | `SQRT` | - | `[val] -> [res]` | `ceil(sqrt(val))`. |