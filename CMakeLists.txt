cmake_minimum_required(VERSION 3.16)

project(IFJ_IAL C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
add_compile_options(-Wall -Wextra -pedantic -g)


# 1. sestaveni souboru pro linkuti
set(LIB_SOURCES
# sem prijdou soubory .c
    src/bst.c
)

# vytvoreni main programu z main.c
add_executable(IFJ-IAL src/main.c ${LIB_SOURCES})

#hlavickove soubory
target_include_directories(IFJ-IAL PRIVATE include)

# 2. sestaveni testu (criterion)
find_package(PkgConfig REQUIRED)
pkg_check_modules(CRITERION REQUIRED criterion)

# aktivace testovani pomoci ctest
enable_testing()

# soubory, ktere chceme testovat
add_executable(runner_tests
    tests/bst_test.c
    ${LIB_SOURCES}
)

target_include_directories(runner_tests PRIVATE include ${CRITERION_INCLUDE_DIRS})
target_link_libraries(runner_tests PRIVATE ${CRITERION_LIBRARIES})

add_test(NAME bst_test COMMAND runner_tests)