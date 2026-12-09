cmake_minimum_required(VERSION 3.16)
project(vinyl_catalog LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/utf-8)   # в исходниках есть русский текст
endif()

option(ENABLE_COVERAGE "Собирать с gcov-инструментацией (GCC/Clang)" OFF)
if(ENABLE_COVERAGE)
    add_compile_options(--coverage -O0 -g)
    add_link_options(--coverage)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Network Widgets Test)

enable_testing()

add_subdirectory(src)      # vinyl_core, vinyl_net
add_subdirectory(server)   # vinyl_server
add_subdirectory(client)   # vinyl_client (GUI)
add_subdirectory(tests)
