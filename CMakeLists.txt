cmake_minimum_required(VERSION 3.6)
project(hashcode_2020)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fopenmp")

add_executable(hashcode_2020 main.cpp)
add_executable(hashcode_2020_training main_training.cpp)
add_executable(hashcode_2020_training_2 main_training_2.cpp)
