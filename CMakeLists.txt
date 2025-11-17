cmake_minimum_required(VERSION 3.30)
project(week12_channel_eq LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
find_package(Eigen3 REQUIRED)
find_package(Python3 COMPONENTS Interpreter Development REQUIRED)

set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

# small static library for non-header-only sources
add_library(week12_lib STATIC
	src/hamming.cpp
	src/conv_viterbi.cpp
	src/lms_equalizer.cpp
)
target_include_directories(week12_lib PUBLIC ${CMAKE_SOURCE_DIR}/src)

# Main executable
add_executable(channel_eq_benchmark src/main.cpp)
target_include_directories(channel_eq_benchmark PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${Python3_INCLUDE_DIRS}
    /usr/include
)
target_link_libraries(channel_eq_benchmark PRIVATE week12_lib ${Python3_LIBRARIES})

enable_testing()
add_subdirectory(tests)
