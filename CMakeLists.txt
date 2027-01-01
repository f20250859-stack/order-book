cmake_minimum_required(VERSION 3.14)
project(order_book CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
if(NOT MSVC)
  add_compile_options(-Wall -Wextra)
endif()
include_directories(include)

add_executable(test_books tests/test_books.cpp)
add_executable(bench bench/bench.cpp)
add_executable(demo examples/demo.cpp)

enable_testing()
add_test(NAME test_books COMMAND test_books)
