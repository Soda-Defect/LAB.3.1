cmake_minimum_required(VERSION 3.16)
project(BinaryTree VERSION 1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(ENABLE_SANITIZERS "Enable ASan and UBSan on GCC/Clang" OFF)

add_library(tree_core INTERFACE)
target_include_directories(tree_core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(MSVC)
  target_compile_options(tree_core INTERFACE /W4 /utf-8)
else()
  target_compile_options(tree_core INTERFACE -Wall -Wextra -Wpedantic)
  if(ENABLE_SANITIZERS)
    target_compile_options(tree_core INTERFACE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(tree_core INTERFACE -fsanitize=address,undefined)
  endif()
endif()
include(FetchContent)
FetchContent_Declare(googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG v1.17.0
  GIT_SHALLOW TRUE
)
set(BUILD_GMOCK OFF)
set(INSTALL_GTEST OFF)
set(gtest_force_shared_crt ON)
FetchContent_MakeAvailable(googletest)

add_executable(tree_tests
  tests/main.cpp
  tests/TreeOperationsTests.cpp
  tests/SearchTreeTests.cpp
  tests/TraversalTests.cpp
  tests/SerializationTests.cpp
  tests/StorageTests.cpp
  tests/StressTests.cpp
)
target_link_libraries(tree_tests PRIVATE tree_core GTest::gtest)
file(GENERATE
  OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/tree-tests-$<CONFIG>.txt"
  CONTENT "$<TARGET_FILE:tree_tests>\n"
)
enable_testing()
include(GoogleTest)
gtest_discover_tests(tree_tests)
