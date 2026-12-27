# Настоящий процесс консоли, включая разбор строк, ошибки, изменение и экспорт.
function(run_session file)
    execute_process(COMMAND "${PROGRAM}" INPUT_FILE "${file}"
        OUTPUT_VARIABLE text ERROR_VARIABLE errors RESULT_VARIABLE status TIMEOUT 20)
    if(NOT status EQUAL 0 OR errors)
        message(FATAL_ERROR "Ошибка сеанса ${status} ${errors}")
    endif()
    set(output "${text}" PARENT_SCOPE)
endfunction()

function(expect_count pattern expected)
    string(REGEX MATCHALL "${pattern}" matches "${output}")
    list(LENGTH matches actual)
    if(NOT actual EQUAL expected)
        message(FATAL_ERROR "Фрагмент «${pattern}» встретился ${actual} раз вместо ${expected}\n${output}")
    endif()
endfunction()

file(REMOVE acceptance.csv generation.csv obsolete.csv "after error.csv")
run_session("${CMAKE_CURRENT_LIST_DIR}/../examples/acceptance.txt")
expect_count("A → B → C    Стоимость 3" 2)
expect_count("Пути из A в D нет" 1)
expect_count("A    Стоимость 0" 1)
expect_count("Компонент связности — 2" 2)
expect_count("Компонент связности — 1" 1)
expect_count("A → B → C → D    Стоимость 3" 2)
expect_count("Проверено[.]" 3)
expect_count("D → C → B → A    Стоимость 3" 1)
expect_count("Пути из D в A нет" 1)
expect_count("проходов 2" 1)
expect_count("BFS    [0-9.]+ мкс, компонент 1" 1)
expect_count("Ошибка[.]" 1)
expect_count("Вес должен быть конечным и неотрицательным" 1)
file(READ acceptance.csv csv)
if(NOT csv MATCHES "bfs_9_us\n4,4,0,9,4,2,1,[0-9.]+,[0-9.]+,[0-9.]+,")
    message(FATAL_ERROR "Неожиданный формат CSV ${csv}")
endif()

run_session("${CMAKE_CURRENT_LIST_DIR}/../examples/generation.txt")
expect_count("Ошибка[.]" 0)
expect_count("E → D → C → B → A    Стоимость 4" 1)
file(READ generation.csv csv)
if(NOT csv MATCHES "\n8,9,0,9,")
    message(FATAL_ERROR "Пропущены параметры случайного графа")
endif()

file(WRITE invalid.txt [=[помощь лишнее
замер A 2
ген случайный 4 7 1 0 0
ген цепь 5 -1 0 0
новый 2x
добавить C D 1 лишнее
добавить C D 1.2x
добавить C D nan
вес A B 1e-500
путь д A C
csv after error.csv
удалить B C
csv obsolete.csv
путь д A C
новый 3
добавить A B 1
добавить B C 0
добавить A C 1.0000000000000002
путь д A C
новый 0
компоненты
проверка
выход
]=])
run_session(invalid.txt)
expect_count("Ошибка[.]" 9)
expect_count("A → B → C    Стоимость 3" 1)
expect_count("A → C    Стоимость 7" 1)
expect_count("Сначала выполните замер текущего графа" 1)
expect_count("В пустом графе нет компонент" 1)
if(EXISTS obsolete.csv OR NOT EXISTS "after error.csv")
    message(FATAL_ERROR "После изменения доступен старый замер или потерян корректный замер")
endif()
expect_count("было 1[.]0000000000000002" 1)

file(REMOVE crlf.csv)
file(WRITE crlf.txt "замер A 1\r\ncsv crlf.csv\r\nвыход\r\n")
run_session(crlf.txt)
expect_count("Ошибка[.]" 0)
if(NOT EXISTS crlf.csv)
    message(FATAL_ERROR "Перенос строки попал в имя файла CSV")
endif()
