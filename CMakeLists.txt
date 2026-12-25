cmake_minimum_required(VERSION 3.16)
project(file_ass_2)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(.)

add_executable(file_ass_2
        BTree.cpp
        BTree.h
        FileManager.cpp
        FileManager.h
        Insert.cpp
        Insert.h
        main.cpp
        Node.h)
