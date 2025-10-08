cmake_minimum_required(VERSION 3.22)
project(dirgrep_cpp_safe VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

get_filename_component(PROJECT_ROOT "${CMAKE_CURRENT_LIST_DIR}" ABSOLUTE)
get_filename_component(REPO_ROOT "${PROJECT_ROOT}/.." ABSOLUTE)

option(DIRGREP_SAFE_ENABLE_SANITIZERS "Enable sanitizers" OFF)

if(MSVC)
  add_compile_options(/W4 /permissive- /EHsc /utf-8)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
  if(DIRGREP_SAFE_ENABLE_SANITIZERS)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
  endif()
endif()

set(NLOHMANN_JSON_INCLUDE "${REPO_ROOT}/dirgrep-cpp/third_party/nlohmann_json")
if(NOT EXISTS "${NLOHMANN_JSON_INCLUDE}/nlohmann/json.hpp")
  message(FATAL_ERROR "nlohmann/json.hpp expected at ${NLOHMANN_JSON_INCLUDE}; run vendor step in dirgrep-cpp.")
endif()
add_library(nlohmann_json INTERFACE)
target_include_directories(nlohmann_json INTERFACE ${NLOHMANN_JSON_INCLUDE})

include(FetchContent)
find_package(GTest CONFIG QUIET)
if(NOT GTest_FOUND)
  message(STATUS "Fetching googletest for safe variant")
  FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.15.2
  )
  FetchContent_MakeAvailable(googletest)
endif()

add_library(dirgrep_safe_lib STATIC
  src/search.cpp
)

target_compile_features(dirgrep_safe_lib PUBLIC cxx_std_20)
target_include_directories(dirgrep_safe_lib
  PUBLIC
    $<BUILD_INTERFACE:${PROJECT_ROOT}/include>
    $<INSTALL_INTERFACE:include>
)

target_link_libraries(dirgrep_safe_lib PUBLIC nlohmann_json)

enable_testing()

add_executable(dirgrep_safe src/main.cpp)
target_link_libraries(dirgrep_safe PRIVATE dirgrep_safe_lib)

add_executable(dirgrep_safe_tests tests/dirgrep_safe_test.cpp)
target_link_libraries(dirgrep_safe_tests PRIVATE dirgrep_safe_lib GTest::gtest_main)

set(_dirgrep_testdata_default "${REPO_ROOT}/testdata")
set(DIRGREP_SAFE_TESTDATA "${_dirgrep_testdata_default}" CACHE PATH "Path to dirgrep safe testdata directory")
if(NOT IS_ABSOLUTE "${DIRGREP_SAFE_TESTDATA}")
  get_filename_component(DIRGREP_SAFE_TESTDATA "${DIRGREP_SAFE_TESTDATA}" ABSOLUTE BASE_DIR "${PROJECT_ROOT}")
endif()
message(STATUS "dirgrep-cpp-safe testdata: ${DIRGREP_SAFE_TESTDATA}")
if(NOT EXISTS "${DIRGREP_SAFE_TESTDATA}")
  message(WARNING "dirgrep-cpp-safe testdata path does not exist: ${DIRGREP_SAFE_TESTDATA}")
endif()
file(TO_CMAKE_PATH "${DIRGREP_SAFE_TESTDATA}" DIRGREP_SAFE_TESTDATA_NORMALIZED)
target_compile_definitions(dirgrep_safe_tests PRIVATE DIRGREP_SAFE_TESTDATA_PATH="${DIRGREP_SAFE_TESTDATA_NORMALIZED}")

target_compile_definitions(dirgrep_safe_lib PUBLIC DIRGREP_SAFE_VERSION="0.1.0")

include(GoogleTest)
gtest_discover_tests(dirgrep_safe_tests)
