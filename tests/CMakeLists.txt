add_executable(test_bpsk test_bpsk.cpp)
# include headers from src
target_include_directories(test_bpsk PRIVATE ${CMAKE_SOURCE_DIR}/src)
# link against library (contains hamming implementation)
target_link_libraries(test_bpsk PRIVATE week12_lib)
add_test(NAME test_bpsk COMMAND test_bpsk)

add_executable(test_channel test_channel.cpp)
target_include_directories(test_channel PRIVATE ${CMAKE_SOURCE_DIR}/src)
# channel is header-only but link to week12_lib for consistency
target_link_libraries(test_channel PRIVATE week12_lib)
add_test(NAME test_channel COMMAND test_channel)

add_executable(test_hamming test_hamming.cpp)
target_include_directories(test_hamming PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(test_hamming PRIVATE week12_lib)
add_test(NAME test_hamming COMMAND test_hamming)

add_executable(test_viterbi test_viterbi.cpp)
target_include_directories(test_viterbi PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(test_viterbi PRIVATE week12_lib)
add_test(NAME test_viterbi COMMAND test_viterbi)

add_executable(test_lms test_lms.cpp)
target_include_directories(test_lms PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(test_lms PRIVATE week12_lib)
add_test(NAME test_lms COMMAND test_lms)

