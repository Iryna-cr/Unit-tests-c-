cmake_minimum_required(VERSION 3.16)
project(CppOrderUnitTests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(order_tests
    order.cpp
    tests/order_tests.cpp
)

target_include_directories(order_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

enable_testing()
add_test(NAME order_unit_tests COMMAND order_tests)
