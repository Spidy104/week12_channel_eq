add_executable(test_bpsk test_bpsk.cpp)
# include headers from src
target_include_directories(test_bpsk PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(test_bpsk PRIVATE week12_lib)
add_test(NAME test_bpsk COMMAND test_bpsk)

add_executable(test_channel test_channel.cpp)
target_include_directories(test_channel PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(test_channel PRIVATE week12_lib)
add_test(NAME test_channel COMMAND test_channel)

add_executable(test_hamming test_hamming.cpp)
target_include_directories(test_hamming PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(test_hamming PRIVATE week12_lib)
add_test(NAME test_hamming COMMAND test_hamming)
