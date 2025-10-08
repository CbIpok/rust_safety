cmake_minimum_required(VERSION 3.22)
project(dirgrep VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

get_filename_component(PROJECT_ROOT "${CMAKE_CURRENT_LIST_DIR}" ABSOLUTE)
get_filename_component(REPO_ROOT "${PROJECT_ROOT}/.." ABSOLUTE)

message(STATUS "dirgrep-cpp project root: ${PROJECT_ROOT}")
message(STATUS "dirgrep-cpp repo root: ${REPO_ROOT}")

option(DIRGREP_ENABLE_SANITIZERS "Enable Address/UB sanitizers" OFF)
option(DIRGREP_ENABLE_TSAN "Enable ThreadSanitizer" OFF)

if(MSVC)
  add_compile_options(/W4 /permissive- /EHsc)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
  if(DIRGREP_ENABLE_SANITIZERS)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
  endif()
  if(DIRGREP_ENABLE_TSAN)
    add_compile_options(-fsanitize=thread -fno-omit-frame-pointer)
    add_link_options(-fsanitize=thread)
  endif()
endif()

set(NLOHMANN_JSON_INCLUDE "${PROJECT_ROOT}/third_party/nlohmann_json")
if(NOT EXISTS "${NLOHMANN_JSON_INCLUDE}/nlohmann/json.hpp")
  message(FATAL_ERROR "Expected nlohmann/json.hpp under ${NLOHMANN_JSON_INCLUDE}; run the vendor step.")
endif()
add_library(nlohmann_json INTERFACE)
target_include_directories(nlohmann_json INTERFACE ${NLOHMANN_JSON_INCLUDE})

find_package(GTest CONFIG QUIET)
if(NOT GTest_FOUND)
  include(FetchContent)
  message(STATUS "GTest not found; fetching from source")
  FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.15.2
  )
  FetchContent_MakeAvailable(googletest)
endif()

add_library(dirgrep_lib STATIC
  src/search.cpp
)

target_compile_features(dirgrep_lib PUBLIC cxx_std_20)
target_include_directories(dirgrep_lib
  PUBLIC
    $<BUILD_INTERFACE:${PROJECT_ROOT}/include>
    $<INSTALL_INTERFACE:include>
)

enable_testing()

add_executable(dirgrep src/main.cpp)
target_link_libraries(dirgrep PRIVATE dirgrep_lib nlohmann_json)

add_executable(dirgrep_tests tests/dirgrep_test.cpp)
target_link_libraries(dirgrep_tests PRIVATE dirgrep_lib GTest::gtest_main)

set(_dirgrep_testdata_default "${REPO_ROOT}/testdata")
set(DIRGREP_TESTDATA "${_dirgrep_testdata_default}" CACHE PATH "Path to dirgrep testdata directory")
set(_dirgrep_testdata "${DIRGREP_TESTDATA}")
if(NOT IS_ABSOLUTE "${_dirgrep_testdata}")
  get_filename_component(_dirgrep_testdata "${_dirgrep_testdata}" ABSOLUTE BASE_DIR "${PROJECT_ROOT}")
endif()
message(STATUS "dirgrep-cpp testdata: ${_dirgrep_testdata}")
if(NOT EXISTS "${_dirgrep_testdata}")
  message(WARNING "dirgrep-cpp testdata path does not exist: ${_dirgrep_testdata}")
endif()
file(TO_CMAKE_PATH "${_dirgrep_testdata}" DIRGREP_TESTDATA_NORMALIZED)
target_compile_definitions(dirgrep_tests PRIVATE DIRGREP_TESTDATA_PATH="${DIRGREP_TESTDATA_NORMALIZED}")

include(GoogleTest)
gtest_discover_tests(dirgrep_tests)
