cmake_minimum_required(VERSION 3.16)

project(IFJ-IAL VERSION 0.1 LANGUAGES C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_compile_options(-Wall -Wextra -pedantic -g)

set(IFJ-IAL
    src/main.c)

add_executable(prekladac ${IFJ-IAL})

#target_include_directories(IFJ-IAL PRIVATE include)