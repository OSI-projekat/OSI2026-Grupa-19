cmake_minimum_required(VERSION 3.16)
project(OSI2026_Grupa19 LANGUAGES CXX)

# Jedinstven C++ standard na svim platformama
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Warning flagovi prilagođeni kompajleru
function(enable_project_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

foreach(mod ulaz clanovi common zaposleni)
    add_executable(${mod} src/${mod}/main.cpp)
    enable_project_warnings(${mod})
endforeach()