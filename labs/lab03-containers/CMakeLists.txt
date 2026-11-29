add_library(lab03_core STATIC src/race_stats.cpp)
target_include_directories(lab03_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(lab03_core PUBLIC cs106l_warnings)

add_executable(lab03_demo main.cpp)
target_link_libraries(lab03_demo PRIVATE lab03_core)

add_executable(lab03_tests tests/test_race_stats.cpp ${PROJECT_SOURCE_DIR}/common/test_main.cpp)
target_link_libraries(lab03_tests PRIVATE lab03_core testfw)
add_test(NAME lab03_containers COMMAND lab03_tests)
