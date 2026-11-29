add_library(lab08_core STATIC src/string.cpp)
target_include_directories(lab08_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(lab08_core PUBLIC cs106l_warnings)

add_executable(lab08_demo main.cpp)
target_link_libraries(lab08_demo PRIVATE lab08_core)

add_executable(lab08_tests tests/test_string.cpp ${PROJECT_SOURCE_DIR}/common/test_main.cpp)
target_link_libraries(lab08_tests PRIVATE lab08_core testfw)
add_test(NAME lab08_special_members COMMAND lab08_tests)
