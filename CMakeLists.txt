cmake_minimum_required(VERSION 3.16)
project(cs106l_notes_labs LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

option(CS106L_SANITIZE "Build with AddressSanitizer + UBSan (GCC/Clang only)" OFF)
option(CS106L_WERROR "Treat warnings as errors" OFF)
option(CS106L_BUILD_BENCH "Build the micro-benchmark target" ON)
option(CS106L_COVERAGE "Instrument with gcov for line coverage" OFF)

# ---------------------------------------------------------------------------
# A single interface target carries the warning flags for every lab, so all
# code in this repository is held to the same standard.
# ---------------------------------------------------------------------------
add_library(cs106l_warnings INTERFACE)
if(MSVC)
  target_compile_options(cs106l_warnings INTERFACE /W4 /permissive- /utf-8)
  if(CS106L_WERROR)
    target_compile_options(cs106l_warnings INTERFACE /WX)
  endif()
else()
  target_compile_options(cs106l_warnings INTERFACE
    -Wall -Wextra -Wpedantic -Wshadow -Wnon-virtual-dtor -Wcast-qual)
  if(CS106L_WERROR)
    target_compile_options(cs106l_warnings INTERFACE -Werror)
  endif()
endif()

if(CS106L_SANITIZE)
  if(MSVC)
    message(WARNING "CS106L_SANITIZE is not supported with MSVC; ignoring.")
  else()
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer -g)
    add_link_options(-fsanitize=address,undefined)
  endif()
endif()

if(CS106L_COVERAGE)
  if(MSVC)
    message(WARNING "CS106L_COVERAGE requires GCC or Clang; ignoring.")
  else()
    add_compile_options(--coverage -O0 -g)
    add_link_options(--coverage)
  endif()
endif()

enable_testing()

# ---------------------------------------------------------------------------
# common/: a ~150 line test framework so labs need no third-party dependency.
# ---------------------------------------------------------------------------
add_library(testfw STATIC common/test_framework.cpp)
target_include_directories(testfw PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/common)
target_link_libraries(testfw PUBLIC cs106l_warnings)

add_subdirectory(labs)

if(CS106L_BUILD_BENCH)
  add_subdirectory(bench)
endif()
