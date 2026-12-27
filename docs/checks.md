# Протокол проверки

Проверка 27 декабря 2026 года. macOS 27.3 (26C62), arm64, Apple M1. Apple Clang 21.0.0, CMake 4.2.3, GoogleTest 1.17.0, Qt Widgets 5.15.19. Команды выполняются из корня репозитория.

| Режим | Что запущено | Результат |
|---|---|---|
| Debug с Qt | 49 проверок GoogleTest, консоль и окно | 51 из 51 |
| Debug с ASan и UBSan | Те же тесты, включая окно без экрана | 51 из 51, сообщений санитайзеров нет |
| Release без Qt | 49 проверок GoogleTest и консоль | 50 из 50 |
| Серия Release | 24 входа, 15 пар на вход | 720 измерений, проверены 48 медиан |
| Отдельная проверка памяти | Обычная Debug без санитайзеров | Результаты по процессам ниже |

## Сборки в отдельных каталогах

```sh
cmake -S . -B build-final -DCMAKE_BUILD_TYPE=Debug
cmake --build build-final --parallel
ctest --test-dir build-final --output-on-failure

cmake -S . -B build-audit -DCMAKE_BUILD_TYPE=Debug -DLAB_SANITIZERS=ON
cmake --build build-audit --parallel
ctest --test-dir build-audit --output-on-failure

cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release -DLAB_GUI=OFF
cmake --build build-release --parallel
ctest --test-dir build-release --output-on-failure
./build-release/lab3_bench build-release/series.csv
python3 tools/chart.py build-release/series.csv build-release/series.svg
```

Санитайзеры включены флагами `-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all`. При сборке без Qt из списка уходит только `Qt.Smoke`. Один запуск GoogleTest проверяет много графов, поэтому число тестов отличается от числа запросов.

## Контроль корректности

- [Сценарий консоли](../tests/console.cmake) подаёт [команды приёмки](../examples/acceptance.txt) на стандартный ввод. Дважды виден путь A–B–C за 3, прямая связь стоит 7, D недостижима, путь в A стоит 0. После добавления C–D веса 0 обе проверки A–D дают 3, включая повтор после отклонения −1. В файле `build-final/console-test/acceptance.csv` проверяются заголовок, параметры 4, 4, 0, 9 и обе медианы. Дополнительно проверены неверный ввод, сохранение замера при ошибке, сброс при правке и различение 1 и 1.0000000000000002 в трассировке.
- [Генерация](../tests/generator_test.cpp) охватывает все допустимые числа рёбер при V до 10 и почти полный граф с V = 1 000, E = 499 499. Проверяются точное число связей, обе записи, границы и воспроизводимость.
- [Верификация](../tests/verification_test.cpp) перебирает V от 1 до 10, все E и все источники для одного случайного графа на каждую пару размеров. Это 175 графов и 1 375 запросов. Дополнительно проверены дробные веса при V = 80, переход выше границы Флойда, равные оптимумы и намеренно испорченные ответы.
- [Окно](../src/ui.cpp) запускается через `--smoke`. Проверяются начальный маршрут, компоненты, добавление нулевого ребра, другой алгоритм, доступность экспорта, отклонение −1, удаление, невозможный размер генерации и пустой граф. Проверены снимки в обычном режиме macOS и без экрана. [Пример окна](example.png).
- В ядре и перенесённых коллекциях нет стандартных контейнеров, итераторов, вызовов стандартных алгоритмов или умных указателей. Текст, потоки, проверка чисел, часы и исключения используются по назначению. [Изменения коллекций](collections.md) перечислены отдельно.

## Утечки памяти на macOS

```sh
cmake --build build-final --target qt_baseline
(
  cd build-final
  leaks --atExit -- ./lab_tests
  leaks --atExit -- ./lab3 < ../examples/acceptance.txt
  leaks --atExit -- ./lab3_bench memory.csv
  QT_QPA_PLATFORM=cocoa leaks --atExit -- ./lab3_ui --smoke cocoa.png
  QT_QPA_PLATFORM=cocoa leaks --atExit -- ./qt_baseline
  QT_QPA_PLATFORM=offscreen leaks --atExit -- ./lab3_ui --smoke offscreen.png
  QT_QPA_PLATFORM=offscreen leaks --atExit -- ./qt_baseline
)
```

| Процесс | Объекты, отмеченные leaks | Байт |
|---|---:|---:|
| Все тесты GoogleTest | 0 | 0 |
| Консоль, пример с экспортом | 0 | 0 |
| Серия замеров | 0 | 0 |
| Окно Qt, Cocoa | 2 | 224 |
| Минимальное окно, Cocoa | 2 | 224 |
| Окно Qt, offscreen | 88 | 6 480 |
| Минимальное окно, offscreen | 88 | 6 480 |

У Qt оба запуска `leaks` с каждым плагином вернули код 1. В Cocoa отмечен цикл `QEventDispatcherUNIX` при создании `QApplication`. В offscreen видны выделения шрифтов в `libqoffscreen.dylib` и объекты экрана. [Контрольная программа](../tests/qt_baseline.cpp) открывает только поле ввода и не линкуется с библиотекой графов. Она воспроизводит те же количества и объёмы. Это указывает на вклад платформенных модулей Qt в данном окружении. Для всего процесса GUI нулевого отчёта нет. Исключения и фильтры для отчёта не применялись. На этом Mac утилита предупреждает об ограниченном доступе к содержимому памяти процессов.

## Границы проверки

Проверены команды сборки всех четырёх профилей VS Code, консольная запись CSV и общий обработчик экспорта. Не проверены ручной выбор файла системным диалогом, запуск из панели VS Code мышью, Qt 6, другие ОС и компиляторы. Замеры относятся к одной машине. Страницы Word проверены после рендеринга в LibreOffice, отображение в Microsoft Word отдельно не проверялось.
