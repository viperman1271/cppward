// Copyright (c) 2026 Michael Filion
// This code is licensed under the MIT License (MIT).
// SPDX-License-Identifier: MIT

#include <catch2/catch_test_macros.hpp>
#include <nlohmann/json.hpp>

#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <fstream>
#include <string>
#include <string_view>

#ifndef _WIN32
#include <sys/wait.h>
#endif

namespace CppWard
{
namespace
{
// Paths come from CMakeLists.txt.
constexpr std::string_view CPPWARD_PATH{ CPPWARD_EXECUTABLE };
constexpr std::string_view INPUTS_DIR{ CPPWARD_TEST_INPUTS_DIR };
constexpr std::string_view OUTPUT_DIR{ CPPWARD_TEST_OUTPUT_DIR };

struct RunResult
{
    int ExitCode{};
    nlohmann::json Report;
};

[[nodiscard]] int RunCommand(const std::string& command)
{
#ifdef _WIN32
    // cmd /c strips the outer quotes of a command that starts with one, so quote it all again.
    return std::system(std::format("\"{}\"", command).c_str());
#else
    const int status = std::system(command.c_str());
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
#endif
}

// Runs cppward on an input file under src/tests and reads the JSON report it writes.
[[nodiscard]] RunResult RunCppWard(std::string_view inputName)
{
    const std::filesystem::path input{ std::filesystem::path{ INPUTS_DIR } / inputName };
    const std::filesystem::path report{ std::filesystem::path{ OUTPUT_DIR } / std::filesystem::path{ inputName }.replace_extension(".json") };

    std::filesystem::remove(report);

    const std::string command{ std::format(R"("{}" "{}" --report="{}" -- -std=c++23)", CPPWARD_PATH, input.string(), report.string()) };

    RunResult result;
    result.ExitCode = RunCommand(command);

    std::ifstream file(report);
    if (file.is_open())
    {
        result.Report = nlohmann::json::parse(file, nullptr, false);
    }

    return result;
}

void TestNumberOfExpectedIssues(const std::uint32_t expectedIssues, std::string_view inputName)
{
    const RunResult result{ RunCppWard(inputName) };

    CHECK(result.ExitCode == 0);
    REQUIRE(result.Report.is_object());
    REQUIRE(result.Report.contains("total_issues"));
    CHECK(result.Report["total_issues"].get<std::uint32_t>() == expectedIssues);
}
} // namespace

TEST_CASE("cppward reports every reserved identifier in simple.cpp")
{
    // Every '// ... : reserved' annotation: 21 in simple.cpp
    constexpr std::uint32_t EXPECTED_ISSUES = 26;
    constexpr std::string_view FILE_NAME = "simple.cpp";

    TestNumberOfExpectedIssues(EXPECTED_ISSUES, FILE_NAME);
}

TEST_CASE("cppward reports every reserved identifier in header.cpp")
{
    // Every '// ... : reserved' annotation: 21 in simple.cpp
    constexpr std::uint32_t EXPECTED_ISSUES = 26;
    constexpr std::string_view FILE_NAME = "header.cpp";

    TestNumberOfExpectedIssues(EXPECTED_ISSUES, FILE_NAME);
}

TEST_CASE("cppward skips functions whose name is not an identifier")
{
    // Every '// ... : reserved' annotation: 2 in special_names.cpp
    constexpr std::uint32_t EXPECTED_ISSUES = 2;
    constexpr std::string_view FILE_NAME = "special_names.cpp";

    TestNumberOfExpectedIssues(EXPECTED_ISSUES, FILE_NAME);
}

// TEST_CASE("cppward reports every reserved identifier in pedantic.cpp")
// {
//     // Every '// ... : reserved' annotation: 310 in pedantic.cpp and 54 in pedantic.hpp.
//     constexpr std::uint32_t EXPECTED_ISSUES = 364;
//     constexpr std::string_view FILE_NAME = "pedantic.cpp";
//
//     TestNumberOfExpectedIssues(EXPECTED_ISSUES, FILE_NAME);
// }

} // namespace CppWard
