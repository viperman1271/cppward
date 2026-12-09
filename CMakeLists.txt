cmake_minimum_required(VERSION 3.20)

project(cppward VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Every executable and library goes to bin/ (multi-config generators add a Debug/ or Release/ subfolder)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin)

source_group("" FILES
    src/cppward/main.cpp
    vcpkg.json
)

add_executable(cppward
    src/cppward/main.cpp
    vcpkg.json
)

if(MSVC)
    target_compile_options(cppward PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(cppward PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Coding standard checks (docs/adr/0002-linting.md): cmake --build build --target lint
add_custom_target(lint
    COMMAND ${CMAKE_COMMAND} -DBUILD_DIR=${CMAKE_BINARY_DIR} -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/lint.cmake
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    USES_TERMINAL
    VERBATIM
)

# Reformats every C++ file with clang-format: cmake --build build --target format
add_custom_target(format
    COMMAND ${CMAKE_COMMAND} -DFIX=ON -DSTEPS=format -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/lint.cmake
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    USES_TERMINAL
    VERBATIM
)
