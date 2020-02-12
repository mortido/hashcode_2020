cmake_minimum_required(VERSION 3.6)
project(hashcode_2020)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fopenmp")

set(SOURCE_FILES main.cpp)
add_executable(hashcode_2020 ${SOURCE_FILES})
