# Micro-benchmarks are built as a normal target but never registered with CTest:
# they take seconds, not milliseconds, and their numbers only mean something in
# an optimised build. -O2 is forced here so a Debug build cannot silently
# produce numbers that are 10x too slow.
add_executable(cs106l_bench bench_main.cpp)
target_link_libraries(cs106l_bench PRIVATE cs106l_warnings)

if(MSVC)
  target_compile_options(cs106l_bench PRIVATE /O2)
else()
  target_compile_options(cs106l_bench PRIVATE -O2)
endif()
