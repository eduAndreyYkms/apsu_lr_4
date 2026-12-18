# ЛР 4 — вариант 9: машина Тьюринга `w → w#w`

Табличный интерпретатор по алфавиту `{a,b,A,B,#,_}`. Символ `_` — пустая ячейка,
`A`, `B` — временные метки прочитанных символов. Исходная строка после копирования восстанавливается.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
./build/isaev_turing abab --trace
```

Алгоритм, таблица команд, ручные трассы, сложность и измерения — в [отчёте](docs/REPORT.md).
