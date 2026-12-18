cmake_minimum_required(VERSION 3.21)
project(Lab06 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets)
# Библиотека и программа должны находиться рядом, в том числе в сборках Debug.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
add_library(EditorTools MODULE tools.cpp group.cpp objects.h)
target_link_libraries(EditorTools PRIVATE Qt6::Widgets)
set_target_properties(EditorTools PROPERTIES PREFIX "")

