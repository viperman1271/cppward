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
} // namespace

TEST_CASE("cppward reports every reserved identifier in pedantic.cpp")
{
    // Every '// ... : reserved' annotation: 310 in pedantic.cpp and 54 in pedantic.hpp.
    constexpr std::uint32_t EXPECTED_ISSUES = 364;

    const RunResult result{ RunCppWard("pedantic.cpp") };

    CHECK(result.ExitCode == 0);
    REQUIRE(result.Report.is_object());
    REQUIRE(result.Report.contains("total_issues"));
    CHECK(result.Report["total_issues"].get<std::uint32_t>() == EXPECTED_ISSUES);
}

} // namespace CppWard
