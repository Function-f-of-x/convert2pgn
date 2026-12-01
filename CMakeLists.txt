cmake_minimum_required(VERSION 3.15...3.25)

project(convert2pgn LANGUAGES CXX VERSION 1.0.0)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

list(PREPEND CMAKE_PREFIX_PATH "${CMAKE_CURRENT_SOURCE_DIR}/lib/avcpp")

add_executable(convert2pgn
  src/main.cpp
  src/parsor.cpp 
  src/compressor.cpp
)

option(ENABLE_CLANG_TIDY "Enable clang-tidy" ON)

if(ENABLE_CLANG_TIDY)
  find_program(CLANG_TIDY_EXE NAMES clang-tidy)
endif()

if(CLANG_TIDY_EXE)
    set_target_properties(convert2pgn PROPERTIES
        CXX_CLANG_TIDY "${CLANG_TIDY_EXE}"
        C_CLANG_TIDY "${CLANG_TIDY_EXE}"
    )
endif()

target_link_options(convert2pgn PRIVATE -fuse-ld=lld)

find_package(Threads REQUIRED)
find_package(avcpp CONFIG REQUIRED)
target_link_libraries(convert2pgn PRIVATE avcpp::avcpp avcpp::FFmpeg stdc++exp)

target_include_directories(convert2pgn PRIVATE include include/convert2pgn)
