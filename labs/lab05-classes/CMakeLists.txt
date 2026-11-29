add_library(lab05_core STATIC src/bank.cpp)
target_include_directories(lab05_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(lab05_core PUBLIC cs106l_warnings)

add_executable(lab05_demo main.cpp)
target_link_libraries(lab05_demo PRIVATE lab05_core)

add_executable(lab05_tests tests/test_bank.cpp ${PROJECT_SOURCE_DIR}/common/test_main.cpp)
target_link_libraries(lab05_tests PRIVATE lab05_core testfw)
add_test(NAME lab05_classes COMMAND lab05_tests)
