cmake_minimum_required(VERSION 3.12)
project(persistence_spectrum LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(persistence src/main.cpp)

if (MSVC)
  target_compile_options(persistence PRIVATE /W4 /permissive-)
else()
  target_compile_options(persistence PRIVATE -Wall -Wextra -Wpedantic)
endif()
