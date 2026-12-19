cmake_minimum_required(VERSION 3.10)
project(BookStore)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_executable(code
    src/main.cpp
    src/BookStore.cpp
    src/Parser.cpp
    src/Statement.cpp
    src/AccountManager.cpp
    src/BookManager.cpp
    src/LogManager.cpp
)