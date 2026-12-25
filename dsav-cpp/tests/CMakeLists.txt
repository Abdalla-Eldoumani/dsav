# Run them with ctest

add_executable(test-trees trees.cpp)
target_include_directories(test-trees PRIVATE ${CMAKE_SOURCE_DIR}/pure-cpp/include)
add_test(NAME trees COMMAND test-trees)

add_executable(test-animation animation.cpp)
target_link_libraries(test-animation PRIVATE dsav-common)
add_test(NAME animation COMMAND test-animation)
