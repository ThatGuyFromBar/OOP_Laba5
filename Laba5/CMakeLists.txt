cmake_minimum_required(VERSION 3.10)
project(laba5)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(laba5 
    src/main.cpp
    include/forward_list.h  
    include/memory_res.h
)

target_include_directories(laba5 PRIVATE include)

# гугл тесты
include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()
add_executable(tests 
    test/test_solution.cpp
    include/forward_list.h
    include/memory_res.h
)

target_link_libraries(tests gtest_main)
target_include_directories(tests PRIVATE include)
add_test(NAME AllTests COMMAND tests)