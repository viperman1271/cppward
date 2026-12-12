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

# LLVM and Clang (with clang-tidy) come from the vcpkg llvm port; ClangConfig finds LLVM itself
# On Windows LLVM links the DIA SDK, which LLVMConfig only finds from a developer prompt (VSINSTALLDIR),
# so point it at the Visual Studio installation the compiler comes from
if(MSVC AND NOT DEFINED MSVC_DIA_SDK_DIR AND NOT DEFINED ENV{VSINSTALLDIR})
    if(CMAKE_GENERATOR_INSTANCE)
        set(CPPWARD_VS_DIR "${CMAKE_GENERATOR_INSTANCE}")
    else()
        string(FIND "${CMAKE_CXX_COMPILER}" "/VC/Tools/" CPPWARD_VC_INDEX)
        if(CPPWARD_VC_INDEX GREATER -1)
            string(SUBSTRING "${CMAKE_CXX_COMPILER}" 0 ${CPPWARD_VC_INDEX} CPPWARD_VS_DIR)
        endif()
    endif()
    if(CPPWARD_VS_DIR)
        set(MSVC_DIA_SDK_DIR "${CPPWARD_VS_DIR}/DIA SDK" CACHE PATH "Path to the DIA SDK")
    endif()
endif()

find_package(Clang CONFIG REQUIRED)
find_package(LLVM CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION} in ${LLVM_DIR}")

source_group("" FILES
    src/cppward/main.cpp
    vcpkg.json
)

source_group("clang" FILES
    src/cppward/clang/clangtidymoduleregistry.hpp
)

source_group("reporting" FILES
    src/cppward/reporting/report.cpp
    src/cppward/reporting/report.hpp
)

source_group("utils" FILES
    src/cppward/utils/hash.hpp
)

add_executable(cppward
    src/cppward/clang/clangtidymoduleregistry.hpp
    src/cppward/reporting/report.cpp
    src/cppward/reporting/report.hpp
    src/cppward/utils/hash.hpp
    src/cppward/main.cpp
    vcpkg.json
)

target_include_directories(cppward SYSTEM PRIVATE ${LLVM_INCLUDE_DIRS} ${CLANG_INCLUDE_DIRS})
target_include_directories(cppward PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/cppward)
separate_arguments(CPPWARD_LLVM_DEFINITIONS NATIVE_COMMAND "${LLVM_DEFINITIONS}")
target_compile_definitions(cppward PRIVATE ${CPPWARD_LLVM_DEFINITIONS})
target_link_libraries(cppward PRIVATE clangTidy clangTidyMain nlohmann_json::nlohmann_json)

if(MSVC)
    target_compile_options(cppward PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(cppward PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Checks derive from LLVM classes, so they must match how LLVM was built
if(NOT LLVM_ENABLE_RTTI)
    target_compile_options(cppward PRIVATE $<IF:$<CXX_COMPILER_ID:MSVC>,/GR-,-fno-rtti>)
endif()
# Coding standard checks (docs/adr/0002-linting.md): cmake --build build --target lint
add_custom_target(lint
    COMMAND ${CMAKE_COMMAND} -DBUILD_DIR=${CMAKE_BINARY_DIR} -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/lint.cmake
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    USES_TERMINAL
    VERBATIM
)

# Functional tests: run cppward on the inputs in src/tests and check its JSON report
include(CTest)
if(BUILD_TESTING)
    find_package(Catch2 3 CONFIG REQUIRED)
    include(Catch)

    add_executable(cppward_tests
        src/tests/test_inputs.cpp
    )

    target_compile_definitions(cppward_tests PRIVATE
        CPPWARD_EXECUTABLE="$<TARGET_FILE:cppward>"
        CPPWARD_TEST_INPUTS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/src/tests"
        CPPWARD_TEST_OUTPUT_DIR="${CMAKE_CURRENT_BINARY_DIR}/test-output"
    )
    target_link_libraries(cppward_tests PRIVATE Catch2::Catch2WithMain nlohmann_json::nlohmann_json)
    add_dependencies(cppward_tests cppward)

    if(MSVC)
        target_compile_options(cppward_tests PRIVATE /W4 /permissive- /utf-8)
    else()
        target_compile_options(cppward_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    catch_discover_tests(cppward_tests)

    # Unit tests: exercise project code directly, without running cppward
    add_executable(cppward_unit_tests
        src/tests/test_hash.cpp
        src/tests/test_report.cpp
    )

    target_include_directories(cppward_unit_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/cppward)
    target_link_libraries(cppward_unit_tests PRIVATE Catch2::Catch2WithMain)

    if(MSVC)
        target_compile_options(cppward_unit_tests PRIVATE /W4 /permissive- /utf-8)
    else()
        target_compile_options(cppward_unit_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    catch_discover_tests(cppward_unit_tests)
endif()

# Reformats every C++ file with clang-format: cmake --build build --target format
add_custom_target(format
    COMMAND ${CMAKE_COMMAND} -DFIX=ON -DSTEPS=format -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/lint.cmake
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    USES_TERMINAL
    VERBATIM
)
