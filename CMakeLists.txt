cmake_minimum_required(VERSION 4.3)
project(file_ass_2)

set(CMAKE_CXX_STANDARD 14)

include_directories(.)

add_executable(file_ass_2
        BTree.h
        FileManager.cpp
        FileManager.h
        main.cpp
        Node.h)
