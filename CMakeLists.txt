cmake_minimum_required(VERSION 3.16)

project(IFJ_IAL C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
add_compile_options(-Wall -Wextra -pedantic -g)

# 1. Hledání nástrojů
find_program(CLANG_TIDY_BIN NAMES clang-tidy)
find_program(CLANG_FORMAT_BIN NAMES clang-format)

# 2. Sestavení zdrojových souborů
set(LIB_SOURCES
    src/symtable.c
    src/bst.c
    src/scope_manager.c
    src/code_generator.c
)

# Vytvoření hlavního programu
add_executable(IFJ-IAL src/main.c ${LIB_SOURCES}
    include/builtins.h
    src/builtins.c)
target_include_directories(IFJ-IAL PRIVATE include)

# Aktivace clang-tidy pouze pro hlavní aplikaci
if(CLANG_TIDY_BIN)
    set_target_properties(IFJ-IAL PROPERTIES C_CLANG_TIDY "${CLANG_TIDY_BIN};--quiet")
endif()

# Automatický formatter při sestavení
if(CLANG_FORMAT_BIN)
    file(GLOB_RECURSE ALL_FORMAT_FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/src/*.[ch]"
        "${CMAKE_CURRENT_SOURCE_DIR}/include/*.[ch]"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.[ch]"
    )

    add_custom_target(format
        COMMAND ${CLANG_FORMAT_BIN} -i ${ALL_FORMAT_FILES}
        COMMENT "Formatovani kodu pomoci clang-format..."
    )

    # Vynutí spuštění cíle 'format' PŘED kompilací IFJ-IAL
    add_dependencies(IFJ-IAL format)
endif()

# Automaticky linter
if (CLANG_TIDY_BIN)
    file(GLOB_RECURSE ALL_TIDY_FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/src/*.[ch]"
        "${CMAKE_CURRENT_SOURCE_DIR}/include/*.[ch]"
    )

    add_custom_target(linter
        COMMAND ${CLANG_TIDY_BIN} -p "${CMAKE_BINARY_DIR}" --quiet ${ALL_TIDY_FILES}
        COMMENT "Spoustim linter..."
    )

    add_dependencies(IFJ-IAL linter)

endif()

# 3. Sestavení testů (Criterion)
find_package(PkgConfig REQUIRED)
pkg_check_modules(CRITERION REQUIRED criterion)

enable_testing()

add_executable(runner_code_generator_tests
    tests/code_generator_test.c
    ${LIB_SOURCES}
)

target_include_directories(runner_code_generator_tests PRIVATE include SYSTEM PRIVATE ${CRITERION_INCLUDE_DIRS})
target_link_libraries(runner_code_generator_tests PRIVATE ${CRITERION_LIBRARIES})

add_test(NAME code_generator_test COMMAND runner_code_generator_tests)

add_executable(runner_tests
    tests/bst_test.c
    ${LIB_SOURCES}
)

target_include_directories(runner_tests PRIVATE include SYSTEM PRIVATE ${CRITERION_INCLUDE_DIRS})
target_link_libraries(runner_tests PRIVATE ${CRITERION_LIBRARIES})

add_test(NAME bst_test COMMAND runner_tests)

add_executable(runner_symtable_tests
    tests/symtable_test.c
    ${LIB_SOURCES}
)

target_include_directories(runner_symtable_tests PRIVATE include SYSTEM PRIVATE ${CRITERION_INCLUDE_DIRS})
target_link_libraries(runner_symtable_tests PRIVATE ${CRITERION_LIBRARIES})

add_test(NAME symtable_test COMMAND runner_symtable_tests)

add_executable(runner_scope_manager_tests
    tests/scope_manager_test.c
    ${LIB_SOURCES}
)

target_include_directories(runner_scope_manager_tests PRIVATE include SYSTEM PRIVATE ${CRITERION_INCLUDE_DIRS})
target_link_libraries(runner_scope_manager_tests PRIVATE ${CRITERION_LIBRARIES})

add_test(NAME scope_manager_test COMMAND runner_scope_manager_tests)
