add_executable(01_read_counter 01_read_counter.cpp)
target_link_libraries(01_read_counter PRIVATE lt)

add_executable(02_timer_overhead 02_timer_overhead.cpp)
target_link_libraries(02_timer_overhead PRIVATE lt)

add_executable(03_percentiles 03_percentiles.cpp)
target_link_libraries(03_percentiles PRIVATE lt)

add_executable(04_histogram 04_histogram.cpp)
target_link_libraries(04_histogram PRIVATE lt)

add_executable(05_bench 05_bench.cpp)
target_link_libraries(05_bench PRIVATE lt)

add_executable(06_coordinated_omission 06_coordinated_omission.cpp)
target_link_libraries(06_coordinated_omission PRIVATE lt)