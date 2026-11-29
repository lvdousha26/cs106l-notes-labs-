add_library(lab04_core STATIC src/range_algorithms.cpp)
target_include_directories(lab04_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(lab04_core PUBLIC cs106l_warnings)

add_executable(lab04_demo main.cpp)
target_link_libraries(lab04_demo PRIVATE lab04_core)

add_executable(lab04_tests tests/test_range_algorithms.cpp ${PROJECT_SOURCE_DIR}/common/test_main.cpp)
target_link_libraries(lab04_tests PRIVATE lab04_core testfw)
add_test(NAME lab04_iterators COMMAND lab04_tests)
