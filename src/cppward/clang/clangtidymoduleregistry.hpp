// Copyright (c) 2026 Michael Filion
// This code is licensed under the MIT License (MIT).
// SPDX-License-Identifier: MIT

#pragma once

#include <clang-tidy/ClangTidyModule.h>

namespace CppWard
{

template <typename ModuleT, typename ArgT>
class ClangTidyModuleRegistry final
{
public:
    template<typename U>
    ClangTidyModuleRegistry(llvm::StringRef Name, llvm::StringRef Desc, U&& Arg)
        : m_Arg(std::forward<U>(Arg))
        , m_Factory(std::bind(&ClangTidyModuleRegistry<ModuleT, ArgT>::Factory, this)) // [this]() -> std::unique_ptr<clang::tidy::ClangTidyModule> { return std::make_unique<ModuleT>(m_Arg); })
        , m_Entry(Name, Desc, m_Factory)
        , m_Node(m_Entry)
    {
        clang::tidy::ClangTidyModuleRegistry::add_node(&m_Node);
    }

    ~ClangTidyModuleRegistry() = default;

    ClangTidyModuleRegistry(const ClangTidyModuleRegistry&) = delete;
    ClangTidyModuleRegistry& operator=(const ClangTidyModuleRegistry&) = delete;
    ClangTidyModuleRegistry(ClangTidyModuleRegistry&&) = delete;
    ClangTidyModuleRegistry& operator=(ClangTidyModuleRegistry&&) = delete;

private:
    std::unique_ptr<clang::tidy::ClangTidyModule> Factory()
    {
        return std::make_unique<ModuleT>(m_Arg);
    }

private:
    ArgT m_Arg;

    std::function<std::unique_ptr<clang::tidy::ClangTidyModule>()> m_Factory;

    clang::tidy::ClangTidyModuleRegistry::entry m_Entry;
    clang::tidy::ClangTidyModuleRegistry::node m_Node;
};

}


// static ClangTidyModuleRegistry<CppWard::PedanticModule, int> X("cppward-pedantic", "Pedantic checks.", 42);
