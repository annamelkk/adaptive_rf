cmake_minimum_required(VERSION 3.16)

project(adaptive_rf
    VERSION 0.1.0
    LANGUAGES C CXX
)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(adaptive_rf
    src/main.cpp
)

target_include_directories(adaptive_rf
    PRIVATE inc
)
