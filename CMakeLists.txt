cmake_minimum_required(VERSION 3.20)
project(orderbook LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

option(OB_SANITIZE "Build with AddressSanitizer + UBSan" OFF)

add_library(orderbook src/order_book.cpp)
target_include_directories(orderbook PUBLIC src)
target_compile_options(orderbook PUBLIC -Wall -Wextra -Wpedantic)
if(OB_SANITIZE)
  target_compile_options(orderbook PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
  target_link_options(orderbook PUBLIC -fsanitize=address,undefined)
endif()

enable_testing()
add_executable(ob_tests tests/test_main.cpp tests/test_order_book.cpp)
target_link_libraries(ob_tests PRIVATE orderbook)
add_test(NAME ob_tests COMMAND ob_tests)

add_executable(bench_book bench/bench_book.cpp)
target_link_libraries(bench_book PRIVATE orderbook)
