add_library(lab02_core STATIC src/streams_lab.cpp)
target_include_directories(lab02_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(lab02_core PUBLIC cs106l_warnings)

add_executable(lab02_demo main.cpp)
target_link_libraries(lab02_demo PRIVATE lab02_core)

add_executable(lab02_tests tests/test_streams.cpp ${PROJECT_SOURCE_DIR}/common/test_main.cpp)
target_link_libraries(lab02_tests PRIVATE lab02_core testfw)
add_test(NAME lab02_streams COMMAND lab02_tests)

# Copy the sample data next to the demo so the README command works from build/.
add_custom_command(TARGET lab02_demo POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          ${CMAKE_CURRENT_SOURCE_DIR}/data
          $<TARGET_FILE_DIR:lab02_demo>/data)
