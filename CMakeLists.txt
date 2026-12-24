cmake_minimum_required(VERSION 3.20)

project(order_book
    LANGUAGES CXX
)

find_package(GTest REQUIRED)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_compile_options(-Wall -Werror -Wextra)

enable_testing()

add_library(order_book STATIC srcs/book/order_book.cpp srcs/engine/matching_engine.cpp)
target_include_directories(order_book PUBLIC ${PROJECT_SOURCE_DIR}/includes)

function(add_order_book_test TARGET_NAME SOURCE)
    add_executable(${TARGET_NAME} ${SOURCE})
    target_link_libraries(${TARGET_NAME} PRIVATE order_book GTest::gtest_main)
    set_target_properties(${TARGET_NAME} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/tests
    )
    add_test(NAME ${TARGET_NAME} COMMAND ${TARGET_NAME})
endfunction()

add_order_book_test(NewPool tests/test_new_pool.cpp)
add_order_book_test(PriceLevel tests/test_price_level.cpp)
add_order_book_test(OrderBook tests/test_order_book.cpp)
add_order_book_test(MatchingEngine tests/test_engine.cpp)
