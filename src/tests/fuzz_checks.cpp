// Copyright (c) 2026 Michael Filion
// This code is licensed under the MIT License (MIT).
// SPDX-License-Identifier: MIT

// libFuzzer target for cppward's checks (docs/adr/0008-fuzzing.md). It turns the fuzzer's bytes into
// a small C++ program and runs the checks on it in memory. The bytes are not used as source text:
// Clang's parser would reject nearly all of it, and the rest would test Clang instead of cppward.
//
// To see the program a finding comes from: CPPWARD_FUZZ_PRINT=1 bin/cppward_fuzzer <crash file>

// The checks are defined in main.cpp, next to main(). libFuzzer has its own main().
#define main CppWardMain
#include <cppward/main.cpp>
#undef main

#include <clang-tidy/ClangTidy.h>
#include <clang-tidy/ClangTidyDiagnosticConsumer.h>
#include <clang-tidy/ClangTidyOptions.h>
#include <clang/Tooling/CompilationDatabase.h>
#include <llvm/Support/MemoryBuffer.h>
#include <llvm/Support/VirtualFileSystem.h>

#include <fuzzer/FuzzedDataProvider.h>

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <format>
#include <iostream>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace CppWard
{
namespace
{
// The report of the current run. Each input needs its own: a report ignores locations it has already seen.
Report* g_Report = nullptr;

// Registered once for the whole process; creates the checks with the report of the current run.
class FuzzModule final : public clang::tidy::ClangTidyModule
{
public:
    void addCheckFactories(clang::tidy::ClangTidyCheckFactories& factory) override
    {
        PedanticModule(*g_Report).addCheckFactories(factory);
    }
};

clang::tidy::ClangTidyModuleRegistry::Add<FuzzModule> g_FuzzModule("cppward-fuzz", "cppward checks under test.");

// Writes a C++ program chosen by the fuzzer's bytes. Some programs do not compile, which is fine: clang-tidy
// runs the checks on what Clang could parse.
class SourceGenerator final
{
public:
    SourceGenerator(const std::uint8_t* const data, const std::size_t size)
        : m_Provider(data, size)
    {
    }

    [[nodiscard]] std::string Generate()
    {
        while (HasBudget())
        {
            AppendDeclaration(Scope::Namespace, 0);
        }

        return std::move(m_Source);
    }

private:
    enum class Scope : std::uint8_t
    {
        Namespace,
        Class,
        Function
    };

    [[nodiscard]] bool HasBudget()
    {
        constexpr std::size_t maxSourceSize = 16 * 1024;

        return m_Provider.remaining_bytes() > 0 && m_Source.size() < maxSourceSize;
    }

    // A name of up to five pieces, usually made unique by a number. Without it, names can be a single '_',
    // collide with each other or be a redeclaration.
    [[nodiscard]] std::string Name()
    {
        constexpr std::string_view prefixes[] = { "_", "__", "_A", "_a", "a", "A" };
        // The last piece is an e with an acute accent: a letter outside ASCII, in UTF-8.
        constexpr std::string_view pieces[] = { "_", "__", "A", "a", "1", "\xC3\xA9" };

        std::string name{ m_Provider.PickValueInArray(prefixes) };

        const int count = m_Provider.ConsumeIntegralInRange<int>(0, 4);
        for (int i = 0; i < count; ++i)
        {
            name += m_Provider.PickValueInArray(pieces);
        }

        if (m_Provider.ConsumeIntegralInRange<int>(0, 7) != 0)
        {
            ++m_NameCount;
            name += std::to_string(m_NameCount);
        }

        return name;
    }

    void AppendBlock(const Scope scope, const int depth)
    {
        constexpr int maxDepth = 4;
        constexpr int maxDeclarations = 4;

        const int count = depth < maxDepth ? m_Provider.ConsumeIntegralInRange<int>(0, maxDeclarations) : 0;
        for (int i = 0; i < count && HasBudget(); ++i)
        {
            AppendDeclaration(scope, depth + 1);
        }
    }

    void AppendDeclaration(const Scope scope, const int depth)
    {
        const std::string first{ Name() };
        const std::string second{ Name() };
        const std::string third{ Name() };

        switch (m_Provider.ConsumeIntegralInRange<int>(0, 15))
        {
        case 0:
            m_Source += std::format("int {} = 0;\n", first);
            break;
        case 1:
            m_Source += std::format("extern int {0};\nint {0};\n", first);
            break;
        case 2:
            m_Source += std::format("struct {0};\nstruct {0}\n{{\n", first);
            AppendBlock(Scope::Class, depth);
            m_Source += "};\n";
            break;
        case 3:
            m_Source += std::format("template <typename {0}, int {1}>\nstruct {2}\n{{\n", first, second, third);
            AppendBlock(Scope::Class, depth);
            m_Source += std::format("}};\n{}<int, 1> {};\n", third, Name());
            break;
        case 4:
            AppendFunction(scope, depth, first, second);
            break;
        case 5:
            m_Source += std::format("auto {0} = [{1} = 0](int {2}) {{ return {1} + {2}; }};\n", first, second, third);
            break;
        case 6:
            m_Source += std::format("enum {}\n{{\n    {},\n    {}\n}};\n", first, second, third);
            break;
        case 7:
            m_Source += std::format("enum class {} : int\n{{\n    {}\n}};\n", first, second);
            break;
        case 8:
            m_Source += std::format("struct {0}\n{{\n    int X;\n    int Y;\n}};\nauto [{1}, {2}] = {0}{{}};\n", first, second, third);
            break;
        case 9:
            m_Source += std::format("namespace {}\n{{\n", first);
            AppendBlock(scope, depth);
            m_Source += "}\n";
            break;
        case 10:
            m_Source += "extern \"C\"\n{\n";
            AppendBlock(scope, depth);
            m_Source += "}\n";
            break;
        case 11:
            m_Source += std::format("#define {0} {1}\nint {0} = 0;\n", first, second);
            break;
        case 12:
            m_Source += std::format("template <typename {0}>\nconstexpr {0} {1}{{}};\nint {2} = {1}<int>;\n", first, second, third);
            break;
        case 13:
            m_Source += std::format("template <template <typename> class {}, typename... {}>\nstruct {}\n{{\n}};\n", first, second, third);
            break;
        case 14:
            // Declarations without an identifier: special members, an operator, unnamed fields and parameters.
            m_Source += std::format("struct {0}\n{{\n    {0}();\n    ~{0}();\n    operator int() const;\n    int operator()(int) const;\n    int : 3;\n    union\n    {{\n        int {1};\n    }};\n}};\n", first, second);
            break;
        default:
            m_Source += std::format("using {} = int;\ntypedef int {};\nunion\n{{\n    int X;\n}} {};\n", first, second, third);
            break;
        }
    }

    void AppendFunction(const Scope scope, const int depth, const std::string_view name, const std::string_view parameter)
    {
        // Functions cannot be nested, but a lambda can hold the same body.
        if (scope == Scope::Function)
        {
            m_Source += std::format("auto {} = [](int {})\n{{\n", name, parameter);
        }
        else
        {
            m_Source += std::format("inline void {}(int {})\n{{\n", name, parameter);
        }

        AppendBlock(Scope::Function, depth);
        m_Source += scope == Scope::Function ? "};\n" : "}\n";
    }

private:
    FuzzedDataProvider m_Provider;
    std::string m_Source;
    int m_NameCount{};
};

// Runs every cppward check on the source and returns the number of issues. Nothing is read from disk.
[[nodiscard]] std::uint32_t RunChecks(const std::string& source)
{
    constexpr const char* fileName = "/input.cpp";

    Report report;
    g_Report = &report;

    const llvm::IntrusiveRefCntPtr<llvm::vfs::InMemoryFileSystem> files = llvm::makeIntrusiveRefCnt<llvm::vfs::InMemoryFileSystem>();
    files->addFile(fileName, 0, llvm::MemoryBuffer::getMemBufferCopy(source, fileName));
    const llvm::IntrusiveRefCntPtr<llvm::vfs::OverlayFileSystem> overlay = llvm::makeIntrusiveRefCnt<llvm::vfs::OverlayFileSystem>(files);

    clang::tidy::ClangTidyOptions options = clang::tidy::ClangTidyOptions::getDefaults();
    options.Checks = "-*,cppward-*";

    clang::tidy::ClangTidyContext context(std::make_unique<clang::tidy::DefaultOptionsProvider>(clang::tidy::ClangTidyGlobalOptions{}, options));

    // No error limit: after too many errors Clang would stop before the rest of the program.
    const std::vector<std::string> arguments{ "-std=c++23", "-nostdinc", "-ferror-limit=0" };
    const clang::tooling::FixedCompilationDatabase compilations("/", arguments);
    const std::vector<std::string> inputs{ fileName };

    static_cast<void>(clang::tidy::runClangTidy(context, compilations, inputs, overlay, false));

    g_Report = nullptr;

    return report.GetNumErrors();
}
} // namespace
} // namespace CppWard

// Called once by libFuzzer before the first input. Makes sure that the checks really run, as a fuzzer that
// runs nothing finds nothing.
extern "C" int LLVMFuzzerInitialize(int* /*argc*/, char*** /*argv*/)
{
    constexpr std::uint32_t expectedIssues = 3;

    const std::uint32_t issues = CppWard::RunChecks("int _a = 0;\nint _B = 0;\nint c__d = 0;\n");
    if (issues != expectedIssues)
    {
        std::cerr << std::format("The checks reported {} issues instead of {}; they do not run as expected.\n", issues, expectedIssues);
        std::exit(EXIT_FAILURE);
    }

    return 0;
}

// Called by libFuzzer for every input.
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    static const bool printSource = std::getenv("CPPWARD_FUZZ_PRINT") != nullptr;

    const std::string source{ CppWard::SourceGenerator(data, size).Generate() };
    if (printSource)
    {
        std::cerr << source << std::endl;
    }

    static_cast<void>(CppWard::RunChecks(source));

    return 0;
}
