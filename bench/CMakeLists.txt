add_executable(bm_clocks bm_clocks.cpp)
target_link_libraries(bm_clocks PRIVATE lt benchmark::benchmark)

add_executable(bm_compare bm_compare.cpp)
target_link_libraries(bm_compare PRIVATE lt benchmark::benchmark)