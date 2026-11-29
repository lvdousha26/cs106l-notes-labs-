add_library(lab01_core STATIC src/card.cpp)
target_include_directories(lab01_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(lab01_core PUBLIC cs106l_warnings)

add_executable(lab01_demo main.cpp)
target_link_libraries(lab01_demo PRIVATE lab01_core)

add_executable(lab01_tests tests/test_card.cpp ${PROJECT_SOURCE_DIR}/common/test_main.cpp)
target_link_libraries(lab01_tests PRIVATE lab01_core testfw)
add_test(NAME lab01_types_and_structs COMMAND lab01_tests)
