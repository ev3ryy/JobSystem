cmake_minimum_required(VERSION 3.15)
project(JobSystem CXX)

set(CMAKE_CXX_STANDARD 20)

if(WIN32)
    add_compile_definitions(PLATFORM_WINDOWS)
else()
    add_compile_definitions(PLATFORM_POSIX)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -pthread")
endif()

include_directories(include)

file(GLOB_RECURSE SOURCES "src/*.cpp" "include/*.hpp")

add_executable(JobSystemDemo ${SOURCES})