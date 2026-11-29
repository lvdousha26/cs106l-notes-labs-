add_library(lab09_core STATIC src/safety.cpp)
target_include_directories(lab09_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(lab09_core PUBLIC cs106l_warnings)

add_executable(lab09_demo main.cpp)
target_link_libraries(lab09_demo PRIVATE lab09_core)

add_executable(lab09_tests tests/test_safety.cpp ${PROJECT_SOURCE_DIR}/common/test_main.cpp)
target_link_libraries(lab09_tests PRIVATE lab09_core testfw)
add_test(NAME lab09_optional_raii_smart_pointers COMMAND lab09_tests)
