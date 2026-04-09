cmake_minimum_required(VERSION 3.14)
project(SignalSlotDemo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Add include path for examples
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../include)

add_executable(basic_demo main_basic.cpp)
target_link_libraries(basic_demo PRIVATE Threads::Threads)

add_executable(multi_arg_demo main_multi_arg.cpp)
target_link_libraries(multi_arg_demo PRIVATE Threads::Threads)

add_executable(async_demo main_async.cpp)
target_link_libraries(async_demo PRIVATE Threads::Threads)

add_executable(type_check_demo main_type_check.cpp)
target_link_libraries(type_check_demo PRIVATE Threads::Threads)