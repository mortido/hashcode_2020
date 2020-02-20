cmake_minimum_required(VERSION 3.6)
project(hashcode_2020)

SET(CMAKE_C_COMPILER /usr/local/bin/gcc-9)
SET(CMAKE_CXX_COMPILER /usr/local/bin/g++-9)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fopenmp")

set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -DDEBUG -O0")
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3")

add_executable(hashcode_2020 main.cpp)

add_custom_target(dist ALL COMMAND ${CMAKE_COMMAND} -E tar cvf solution.tar main.cpp kuddai.h mortido.h core2duo.h run.sh)
