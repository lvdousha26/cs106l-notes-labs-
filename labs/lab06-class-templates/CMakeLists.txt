add_library(lab06_core INTERFACE)
target_include_directories(lab06_core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(lab06_core INTERFACE cs106l_warnings)

add_executable(lab06_demo main.cpp)
target_link_libraries(lab06_demo PRIVATE lab06_core)

add_executable(lab06_tests tests/test_matrix.cpp ${PROJECT_SOURCE_DIR}/common/test_main.cpp)
target_link_libraries(lab06_tests PRIVATE lab06_core testfw)
add_test(NAME lab06_class_templates COMMAND lab06_tests)
