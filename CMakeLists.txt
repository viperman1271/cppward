cmake_minimum_required(VERSION 3.20)

project(cppward VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Dynamic analysis (docs/adr/0007-sanitizers.md): build everything here with AddressSanitizer and
# UndefinedBehaviorSanitizer, and abort on the first finding so that the test fails
option(CPPWARD_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer (GCC and Clang)" OFF)
if(CPPWARD_SANITIZE)
    if(MSVC)
        message(FATAL_ERROR "CPPWARD_SANITIZE needs GCC or Clang on Linux; MSVC has no UndefinedBehaviorSanitizer.")
    endif()
    add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -g)
    add_link_options(-fsanitize=address,undefined)

    # Assertions, which a Release build turns off: assert(), also in the LLVM headers, and the checks in
    # libstdc++ (docs/adr/0008-fuzzing.md)
    add_compile_options(-UNDEBUG -D_GLIBCXX_ASSERTIONS)

    # LLVM's allocator poisons its free memory, but only in code built with AddressSanitizer. The LLVM
    # libraries are not, so they would hand out memory that cppward's code still sees as poisoned
    set(CPPWARD_TEST_PROPERTIES PROPERTIES ENVIRONMENT "ASAN_OPTIONS=allow_user_poisoning=0")
endif()

# Every executable and library goes to bin/ (multi-config generators add a Debug/ or Release/ subfolder)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin)

# LLVM and Clang (with clang-tidy) come from the vcpkg llvm port, or in CI from an official LLVM release
# archive (docs/adr/0006-prebuilt-llvm-in-ci.md); ClangConfig finds LLVM itself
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

# The archives' Findzstd.cmake does not recognise the name vcpkg gives the static zstd library on Windows,
# so load vcpkg's own zstd targets first
find_package(zstd CONFIG QUIET)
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
    src/cppward/clang/tidymain.cpp
    src/cppward/clang/tidymain.hpp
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
    src/cppward/clang/tidymain.cpp
    src/cppward/clang/tidymain.hpp
    src/cppward/reporting/report.cpp
    src/cppward/reporting/report.hpp
    src/cppward/utils/hash.hpp
    src/cppward/main.cpp
    vcpkg.json
)

target_include_directories(cppward SYSTEM PRIVATE ${LLVM_INCLUDE_DIRS} ${CLANG_INCLUDE_DIRS})
target_include_directories(cppward PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
separate_arguments(CPPWARD_LLVM_DEFINITIONS NATIVE_COMMAND "${LLVM_DEFINITIONS}")
target_compile_definitions(cppward PRIVATE ${CPPWARD_LLVM_DEFINITIONS})

# The clang-tidy driver is vendored (src/cppward/clang/tidymain.cpp, docs/adr/0005-vendored-clang-tidy-driver.md),
# so clangTidyMain is not linked: it would register the same cl::opt names again and abort at startup.
# The driver needs what clangTidyMain links (clangTidy, the check modules ClangTidyForceLinker.h
# anchors, the targets it initializes), so take that list from the imported target.
get_target_property(CPPWARD_TIDY_LIBRARIES clangTidyMain INTERFACE_LINK_LIBRARIES)
if(NOT CPPWARD_TIDY_LIBRARIES)
    message(FATAL_ERROR "clangTidyMain lists no link libraries; cannot link the vendored clang-tidy driver.")
endif()

# ClangTidyForceLinker.h includes clang-tidy-config.h, which LLVM generates when it builds clang-tidy
# and the package does not install. Recreate it: LLVM links each optional module into clangTidyMain
# only when its option is on.
if("clangTidyMPIModule" IN_LIST CPPWARD_TIDY_LIBRARIES)
    set(CPPWARD_TIDY_ENABLE_STATIC_ANALYZER 1)
else()
    set(CPPWARD_TIDY_ENABLE_STATIC_ANALYZER 0)
endif()
if("clangTidyCustomModule" IN_LIST CPPWARD_TIDY_LIBRARIES)
    set(CPPWARD_TIDY_ENABLE_CUSTOM_CHECKS 1)
else()
    set(CPPWARD_TIDY_ENABLE_CUSTOM_CHECKS 0)
endif()
file(CONFIGURE
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/generated/clang-tidy-config.h"
    CONTENT "/* Generated by cppward's CMakeLists.txt in place of LLVM's clang-tidy-config.h. */\n\n#ifdef CLANG_TIDY_CONFIG_H\n#error clang-tidy-config.h can only be included once\n#else\n#define CLANG_TIDY_CONFIG_H\n\n#define CLANG_TIDY_ENABLE_STATIC_ANALYZER @CPPWARD_TIDY_ENABLE_STATIC_ANALYZER@\n#define CLANG_TIDY_ENABLE_QUERY_BASED_CUSTOM_CHECKS @CPPWARD_TIDY_ENABLE_CUSTOM_CHECKS@\n\n#endif\n"
    @ONLY)
target_include_directories(cppward SYSTEM PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/generated)

target_link_libraries(cppward PRIVATE ${CPPWARD_TIDY_LIBRARIES} nlohmann_json::nlohmann_json)

if(MSVC)
    target_compile_options(cppward PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(cppward PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Checks derive from LLVM classes, so they must match how LLVM was built
if(NOT LLVM_ENABLE_RTTI)
    target_compile_options(cppward PRIVATE $<IF:$<CXX_COMPILER_ID:MSVC>,/GR-,-fno-rtti>)
endif()
# The Visual Studio generator writes no compile_commands.json, so lint.cmake reads cppward's include
# directories (LLVM, Clang, vcpkg, generated) and definitions from this file instead
file(GENERATE
    OUTPUT "${CMAKE_BINARY_DIR}/lint-flags.cmake"
    CONTENT "set(LINT_INCLUDE_DIRS \"$<TARGET_PROPERTY:cppward,INCLUDE_DIRECTORIES>\")\nset(LINT_DEFINITIONS \"$<TARGET_PROPERTY:cppward,COMPILE_DEFINITIONS>\")\n"
)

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

    catch_discover_tests(cppward_tests ${CPPWARD_TEST_PROPERTIES})

    # Unit tests: exercise project code directly, without running cppward
    add_executable(cppward_unit_tests
        src/tests/test_hash.cpp
        src/tests/test_report.cpp
    )

    target_include_directories(cppward_unit_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(cppward_unit_tests PRIVATE Catch2::Catch2WithMain)

    if(MSVC)
        target_compile_options(cppward_unit_tests PRIVATE /W4 /permissive- /utf-8)
    else()
        target_compile_options(cppward_unit_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    catch_discover_tests(cppward_unit_tests)

    # Fuzzing (docs/adr/0008-fuzzing.md): run the checks on generated programs. libFuzzer comes with Clang
    if(CPPWARD_SANITIZE AND CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
        add_executable(cppward_fuzzer
            src/cppward/clang/tidymain.cpp
            src/cppward/reporting/report.cpp
            src/tests/fuzz_checks.cpp
        )

        target_include_directories(cppward_fuzzer SYSTEM PRIVATE
            ${LLVM_INCLUDE_DIRS}
            ${CLANG_INCLUDE_DIRS}
            ${CMAKE_CURRENT_BINARY_DIR}/generated
        )
        target_include_directories(cppward_fuzzer PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
        target_compile_definitions(cppward_fuzzer PRIVATE ${CPPWARD_LLVM_DEFINITIONS})
        target_link_libraries(cppward_fuzzer PRIVATE ${CPPWARD_TIDY_LIBRARIES} nlohmann_json::nlohmann_json)

        target_compile_options(cppward_fuzzer PRIVATE -Wall -Wextra -Wpedantic -fsanitize=fuzzer)
        target_link_options(cppward_fuzzer PRIVATE -fsanitize=fuzzer)
        if(NOT LLVM_ENABLE_RTTI)
            target_compile_options(cppward_fuzzer PRIVATE -fno-rtti)
        endif()

        # An input that causes a finding is saved in fuzz-findings/
        file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/fuzz-findings")
        add_test(NAME cppward_fuzzer COMMAND cppward_fuzzer
            -max_total_time=60
            -max_len=512
            -len_control=0
            -timeout=30
            -print_final_stats=1
            "-artifact_prefix=${CMAKE_CURRENT_BINARY_DIR}/fuzz-findings/"
        )
        set_tests_properties(cppward_fuzzer ${CPPWARD_TEST_PROPERTIES})
        set_tests_properties(cppward_fuzzer PROPERTIES TIMEOUT 300)
    endif()
endif()

# Reformats every C++ file with clang-format: cmake --build build --target format
add_custom_target(format
    COMMAND ${CMAKE_COMMAND} -DFIX=ON -DSTEPS=format -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/lint.cmake
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    USES_TERMINAL
    VERBATIM
)
