cmake_minimum_required(VERSION 3.15)
project(Festival_OOP_Advanced LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/utf-8 /W4 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

enable_testing()

function(add_task name folder)
    add_executable(${name} ${folder}/main.cpp)
    add_executable(${name}_tests ${folder}/tests.cpp)
    add_test(NAME ${name} COMMAND ${name}_tests)
endfunction()

add_task(screenings 01_screenings)
add_task(gear       02_gear)
add_task(route      03_route)
add_task(montage    04_montage)
