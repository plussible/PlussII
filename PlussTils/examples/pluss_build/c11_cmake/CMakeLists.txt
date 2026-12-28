cmake_minimum_required(VERSION 3.20)
project(inventory CXX)
set(CMAKE_CXX_STANDARD 20)

option(WITH_AUDIT "build the audit program" ON)

list(APPEND CMAKE_PREFIX_PATH ${CMAKE_SOURCE_DIR}/vendor/records)
find_package(records CONFIG REQUIRED)

add_library(stock src/stock.cpp)
target_include_directories(stock PUBLIC include)

add_executable(inventory src/main.cpp)
target_link_libraries(inventory PRIVATE stock records::records)
target_compile_definitions(inventory PRIVATE SHOP_NAME="north")

if(WITH_AUDIT)
  add_executable(audit src/audit.cpp)
  target_link_libraries(audit PRIVATE stock)
endif()

enable_testing()
add_executable(stock_test tests/stock_test.cpp)
target_link_libraries(stock_test PRIVATE stock)
add_test(NAME stock COMMAND stock_test)
