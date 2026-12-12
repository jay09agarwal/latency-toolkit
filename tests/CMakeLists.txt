add_executable(test_sanity test_sanity.cpp)
target_link_libraries(test_sanity PRIVATE lt)
add_test(NAME sanity COMMAND test_sanity)
