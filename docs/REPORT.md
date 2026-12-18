# ЛР 4. Программа для машины Тьюринга — вариант 9

**Преобразование:** `w → w#w`, для любого слова `w ∈ {a,b}*` (включая пустое).

## 1. Соглашения

- Лента состоит из `a,b` (данные), `A,B` (пометки уже скопированного символа), `#` (разделитель), `_` (пустая ячейка).
- Вход записан начиная с ячейки 16; изначально головка на первом символе слова, а при пустом слове — на пустой ячейке.
- Результат — непрерывная строка `w#w` на ленте после остановки в `ISA_HALT`; пометки исходного слова в конце восстанавливаются.
- В `ISA_REJECT` попадаем, если нет допустимой команды или обнаружен выход за границу массива. Программа C90 дополнительно проверяет вход до запуска.

## 2. Алгоритм

1. `ISA_SEEK_END`: пройти до первого `_`, записать `#`.
2. `ISA_RETURN_HOME`: вернуться к левому `_` перед исходным словом.
3. `ISA_FIND_SOURCE`: искать слева направо следующий непомеченный символ. `a→A`, `b→B`, помнить выбранную букву состоянием.
4. `ISA_TO_SEPARATOR_A/B`: пройти до `#`, затем `ISA_APPEND_A/B` — до конца копии, приписать выбранную букву.
5. `ISA_RETURN_HOME` и повторить до `#`, когда все буквы помечены.
6. `ISA_RETURN_FOR_RESTORE`, `ISA_RESTORE_SOURCE`: вернуться к началу, заменить `A→a`, `B→b`, остановиться на `#`.

## 3. Полная таблица команд

Обозначения: `L=-1`, `S=0`, `R=+1`; столбцы — текущее состояние, символ чтения, запись, сдвиг, следующее состояние. **Все строки таблицы непосредственно присутствуют в C-массиве `isaev_copy_rules[]`.**

| Состояние | Прочитано | Записать | Движение | Перейти |
|---|---|---|---|---|
| `ISA_SEEK_END` | `a` | `a` | R | `ISA_SEEK_END` |
| `ISA_SEEK_END` | `b` | `b` | R | `ISA_SEEK_END` |
| `ISA_SEEK_END` | `_` | `#` | L | `ISA_RETURN_HOME` |
| `ISA_RETURN_HOME` | `a` | `a` | L | `ISA_RETURN_HOME` |
| `ISA_RETURN_HOME` | `b` | `b` | L | `ISA_RETURN_HOME` |
| `ISA_RETURN_HOME` | `A` | `A` | L | `ISA_RETURN_HOME` |
| `ISA_RETURN_HOME` | `B` | `B` | L | `ISA_RETURN_HOME` |
| `ISA_RETURN_HOME` | `#` | `#` | L | `ISA_RETURN_HOME` |
| `ISA_RETURN_HOME` | `_` | `_` | R | `ISA_FIND_SOURCE` |
| `ISA_FIND_SOURCE` | `A` | `A` | R | `ISA_FIND_SOURCE` |
| `ISA_FIND_SOURCE` | `B` | `B` | R | `ISA_FIND_SOURCE` |
| `ISA_FIND_SOURCE` | `a` | `A` | R | `ISA_TO_SEPARATOR_A` |
| `ISA_FIND_SOURCE` | `b` | `B` | R | `ISA_TO_SEPARATOR_B` |
| `ISA_FIND_SOURCE` | `#` | `#` | L | `ISA_RETURN_FOR_RESTORE` |
| `ISA_TO_SEPARATOR_A` | `a` | `a` | R | `ISA_TO_SEPARATOR_A` |
| `ISA_TO_SEPARATOR_A` | `b` | `b` | R | `ISA_TO_SEPARATOR_A` |
| `ISA_TO_SEPARATOR_A` | `A` | `A` | R | `ISA_TO_SEPARATOR_A` |
| `ISA_TO_SEPARATOR_A` | `B` | `B` | R | `ISA_TO_SEPARATOR_A` |
| `ISA_TO_SEPARATOR_A` | `#` | `#` | R | `ISA_APPEND_A` |
| `ISA_TO_SEPARATOR_B` | `a` | `a` | R | `ISA_TO_SEPARATOR_B` |
| `ISA_TO_SEPARATOR_B` | `b` | `b` | R | `ISA_TO_SEPARATOR_B` |
| `ISA_TO_SEPARATOR_B` | `A` | `A` | R | `ISA_TO_SEPARATOR_B` |
| `ISA_TO_SEPARATOR_B` | `B` | `B` | R | `ISA_TO_SEPARATOR_B` |
| `ISA_TO_SEPARATOR_B` | `#` | `#` | R | `ISA_APPEND_B` |
| `ISA_APPEND_A` | `a` | `a` | R | `ISA_APPEND_A` |
| `ISA_APPEND_A` | `b` | `b` | R | `ISA_APPEND_A` |
| `ISA_APPEND_A` | `_` | `a` | L | `ISA_RETURN_HOME` |
| `ISA_APPEND_B` | `a` | `a` | R | `ISA_APPEND_B` |
| `ISA_APPEND_B` | `b` | `b` | R | `ISA_APPEND_B` |
| `ISA_APPEND_B` | `_` | `b` | L | `ISA_RETURN_HOME` |
| `ISA_RETURN_FOR_RESTORE` | `a` | `a` | L | `ISA_RETURN_FOR_RESTORE` |
| `ISA_RETURN_FOR_RESTORE` | `b` | `b` | L | `ISA_RETURN_FOR_RESTORE` |
| `ISA_RETURN_FOR_RESTORE` | `A` | `A` | L | `ISA_RETURN_FOR_RESTORE` |
| `ISA_RETURN_FOR_RESTORE` | `B` | `B` | L | `ISA_RETURN_FOR_RESTORE` |
| `ISA_RETURN_FOR_RESTORE` | `_` | `_` | R | `ISA_RESTORE_SOURCE` |
| `ISA_RESTORE_SOURCE` | `A` | `a` | R | `ISA_RESTORE_SOURCE` |
| `ISA_RESTORE_SOURCE` | `B` | `b` | R | `ISA_RESTORE_SOURCE` |
| `ISA_RESTORE_SOURCE` | `a` | `a` | R | `ISA_RESTORE_SOURCE` |
| `ISA_RESTORE_SOURCE` | `b` | `b` | R | `ISA_RESTORE_SOURCE` |
| `ISA_RESTORE_SOURCE` | `#` | `#` | S | `ISA_HALT` |

## 4. Ручной прогон (типичный ввод `ab`)

| Такт | Состояние | Символ под головкой | Результирующая лента (фрагмент) |
|---|---|---|---|
| 0 | SEEK_END | a | ab |
| 1 | SEEK_END | b | ab |
| 2 | SEEK_END | _ | ab |
| 3 | RETURN_HOME | b | ab# |
| … | FIND_SOURCE | a | ab# |
| … | TO_SEPARATOR_A | b | Ab# |
| … | APPEND_A | _ | Ab# |
| … | FIND_SOURCE | b | Ab#a |
| … | APPEND_B | _ | AB#a |
| … | RESTORE_SOURCE | A / B | AB#ab |
| Конец | HALT | # | ab#ab |

Промежуточные такты без изменения ленты опущены; полную нумерованную трассу выдаёт `./build/isaev_turing ab --trace`. Граничный пример: пустая строка `ε` преобразуется в `#` за 5 тактов.

## 5. Число тактов

Для длины входа `n` алгоритм выполняет `T(n)=3n²+8n+5` тактов, включая `n=0`. Это следует из `n` проходов от очередного символа к концу копии и возврата к началу: общая длина обходов растёт линейно с номером скопированного символа, поэтому сумма имеет порядок `O(n²)`. Проверено на строках `aⁿ`, `n=1...20`:

| n | Такты | n | Такты |
|---:|---:|---:|---:|
| 1 | 16 | 11 | 456 |
| 2 | 33 | 12 | 533 |
| 3 | 56 | 13 | 616 |
| 4 | 85 | 14 | 705 |
| 5 | 120 | 15 | 800 |
| 6 | 161 | 16 | 901 |
| 7 | 208 | 17 | 1008 |
| 8 | 261 | 18 | 1121 |
| 9 | 320 | 19 | 1240 |
| 10 | 385 | 20 | 1365 |

## 6. Дополнительное задание

Для неограниченного алфавита `{a,b}` копирование с проверкой тождества двух половин нельзя реализовать ни конечным автоматом, ни магазинным автоматом: язык `{w#w : w∈{a,b}*}` не является контекстно-свободным; для сохранения произвольной последовательности символов нужна память, позволяющая сравнивать их в исходном порядке. Машина Тьюринга использует ленту.

## 7. Проверка и ограничения

Встроенные CTest перебирают **2047 слов длины 0–10**, также проверяют 10 последовательностей для двух алфавитных символов и формулу для длин 1–20. Диаграмма переходов — `diagrams/turing_copy.drawio`.

**Примечание:** требуется интеграция с `10-turing-machine/mt_programs.c` исходного практикума для формальной сверки с общей средой курса, которая не содержится в предоставленных пустых репозиториях. Текущая версия — автономный табличный интерпретатор C90 с тем же представлением команд.
