add_library(lab07_core STATIC src/search.cpp)
target_include_directories(lab07_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(lab07_core PUBLIC cs106l_warnings)

add_executable(lab07_demo main.cpp)
target_link_libraries(lab07_demo PRIVATE lab07_core)

add_executable(lab07_tests tests/test_search.cpp ${PROJECT_SOURCE_DIR}/common/test_main.cpp)
target_link_libraries(lab07_tests PRIVATE lab07_core testfw)
add_test(NAME lab07_lambdas COMMAND lab07_tests)
