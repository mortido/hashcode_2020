cmake_minimum_required(VERSION 3.6)
project(hashcode_2020)

SET(CMAKE_CXX_COMPILER /usr/local/bin/g++-9)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fopenmp")

add_executable(hashcode_2020_training main_training_2.cpp)
