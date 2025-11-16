cmake_minimum_required(VERSION 3.28)

project("qprof-bw-logger" C CXX)
set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

find_package(QProf REQUIRED)

add_library(qprof STATIC
    src/Profiler.cpp
)
target_include_directories(qprof PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
target_link_libraries(qprof PRIVATE QProf::QProf)
set_target_properties(qprof PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)

add_executable(qprof-bw-logger src/main.cpp)
target_link_libraries(qprof-bw-logger PRIVATE qprof QProf::QProf)
