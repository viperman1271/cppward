// Copyright (c) 2026 Michael Filion
// This code is licensed under the MIT License (MIT).
// SPDX-License-Identifier: MIT

#include <cppward/clang/clangtidymoduleregistry.hpp>
#include <cppward/clang/tidymain.hpp>
#include <cppward/reporting/report.hpp>

#include <clang-tidy/ClangTidyCheck.h>
#include <clang-tidy/ClangTidyModule.h>
#include <clang/ASTMatchers/ASTMatchers.h>
#include <llvm/ADT/StringExtras.h>
#include <llvm/Support/CommandLine.h>
#include <llvm/Support/InitLLVM.h>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <string_view>
#include <vector>

namespace CppWard
{
#ifdef _WIN32
constexpr std::string_view Endl{ "\r\n" }; // NOLINT(readability-identifier-naming)
#else
constexpr std::string_view Endl{ "\n" }; // NOLINT(readability-identifier-naming)
#endif

namespace
{
// Each identifier gets one warning, even when it breaks several reserved-name rules. The checks defer in this order:
// DoubleUnderscoreIdentifierCheck ('__' anywhere), UnderscoreUpperCaseIdentifierCheck ('_' then an uppercase letter),
// GlobalVariableCheck ('_' in the global namespace).
[[nodiscard]] bool ContainsDoubleUnderscore(const llvm::StringRef name)
{
    return name.contains("__");
}

[[nodiscard]] bool StartsWithUnderscoreUppercase(const llvm::StringRef name)
{
    return name.size() >= 2 && name[0] == '_' && llvm::isUpper(name[1]);
}

// True for the one declaration that reports a redeclared name: its definition when it has one (forward and extern
// declarations are not reported), else its first declaration in the main file. Declarations outside the main file
// are never matched, so a name first declared in a header is reported by the first declaration inside the main file.
[[nodiscard]] bool IsReportingDecl(const clang::Decl* const decl, const clang::SourceManager& sourceManager)
{
    const clang::Decl* definition = nullptr;

    if (const clang::VarDecl* const var = llvm::dyn_cast<clang::VarDecl>(decl))
    {
        definition = var->getDefinition();
    }
    else if (const clang::TagDecl* const tag = llvm::dyn_cast<clang::TagDecl>(decl))
    {
        definition = tag->getDefinition();
    }

    if (definition != nullptr)
    {
        return definition == decl;
    }

    for (const clang::Decl* previous = decl->getPreviousDecl(); previous != nullptr; previous = previous->getPreviousDecl())
    {
        if (sourceManager.isInMainFile(sourceManager.getExpansionLoc(previous->getBeginLoc())))
        {
            return false;
        }
    }

    return true;
}

[[nodiscard]] llvm::StringRef GetIdentifierName(const clang::NamedDecl* const decl)
{
    const clang::IdentifierInfo* const identifier = decl->getIdentifier();

    return identifier != nullptr ? identifier->getName() : llvm::StringRef{};
}
} // namespace

class DoubleUnderscoreIdentifierCheck final : public clang::tidy::ClangTidyCheck
{
public:
    DoubleUnderscoreIdentifierCheck(llvm::StringRef name, clang::tidy::ClangTidyContext* ctx, Report& report)
        : ClangTidyCheck(name, ctx)
        , m_Report(report)
    {
    }

    void registerMatchers(clang::ast_matchers::MatchFinder* finder) override
    {
        finder->addMatcher(                                                                                     // register one matcher on the finder
            clang::ast_matchers::varDecl(                                                                       // every variable declaration (globals, locals, statics, members, parameters)
                clang::ast_matchers::unless(clang::ast_matchers::parmVarDecl()),
                clang::ast_matchers::unless(clang::ast_matchers::isImplicit()),                                 // skip compiler-generated variables (range-for __range/__begin, lambda captures)
                clang::ast_matchers::unless(clang::ast_matchers::isTemplateInstantiation()),                    // skip variables that are themselves instantiations (variable template specializations)
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip variables nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()),      // an instantiated function template
                        clang::ast_matchers::varDecl(clang::ast_matchers::isTemplateInstantiation()))))),       // an instantiated variable template; so each template is reported once, from its definition
                clang::ast_matchers::unless(clang::ast_matchers::isExpansionInSystemHeader()))                  // skip system headers (incl. the STL)
                .bind("decl"),                                                                                  // every matcher binds one node; plain declarations as "decl"
            this);

        finder->addMatcher(                                                                                     // register one matcher on the finder
            clang::ast_matchers::parmVarDecl(                                                                   // every variable declaration (globals, locals, statics, members, parameters)
                clang::ast_matchers::unless(clang::ast_matchers::isImplicit()),                                 // skip compiler-generated variables (range-for __range/__begin, lambda captures)
                clang::ast_matchers::unless(clang::ast_matchers::isTemplateInstantiation()),                    // skip variables that are themselves instantiations (variable template specializations)
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip variables nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()),      // an instantiated function template
                        clang::ast_matchers::varDecl(clang::ast_matchers::isTemplateInstantiation()))))),       // an instantiated variable template; so each template is reported once, from its definition
                clang::ast_matchers::unless(clang::ast_matchers::isExpansionInSystemHeader()))                  // skip system headers (incl. the STL)
                .bind("decl"),                                                                                  // every matcher binds one node; plain declarations as "decl"
            this);

        finder->addMatcher(                                                                                     // register one matcher on the finder
            clang::ast_matchers::fieldDecl(                                                                     // every non-static data member (incl. bit-fields)
                clang::ast_matchers::unless(clang::ast_matchers::isImplicit()),                                 // skip compiler-generated fields (lambda capture fields, anonymous struct/union members)
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip fields nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()))))),  // an instantiated function template (local classes); so each template is reported once, from its definition
                clang::ast_matchers::unless(clang::ast_matchers::isExpansionInSystemHeader()))                  // skip system headers (incl. the STL)
                .bind("decl"),                                                                                  // every matcher binds one node; plain declarations as "decl"
            this);                                                                                              // this check receives the matches in check()

        finder->addMatcher(
            clang::ast_matchers::classTemplateDecl(
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip fields nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()))))),  // an instantiated function template (local classes); so each template is reported once, from its definition
                clang::ast_matchers::unless(clang::ast_matchers::isExpansionInSystemHeader()))                  // skip system headers (incl. the STL)
                .bind("template"),                                                                              // templates as "template", for their template parameters
            this);

        finder->addMatcher(
            clang::ast_matchers::functionTemplateDecl(
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip fields nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()))))),  // an instantiated function template (local classes); so each template is reported once, from its definition
                clang::ast_matchers::unless(clang::ast_matchers::isExpansionInSystemHeader()))                  // skip system headers (incl. the STL)
                .bind("template"),                                                                              // templates as "template", for their template parameters
            this);

        finder->addMatcher(
            clang::ast_matchers::cxxRecordDecl(
                clang::ast_matchers::unless(clang::ast_matchers::isImplicit()),                                 // skip compiler-generated (::ClassName)
                clang::ast_matchers::unless(clang::ast_matchers::isTemplateInstantiation()),                    // skip classes that are instantiations
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip fields nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()))))),  // an instantiated function template (local classes); so each template is reported once, from its definition
                clang::ast_matchers::unless(clang::ast_matchers::isExpansionInSystemHeader()))                  // skip system headers (incl. the STL)
                .bind("decl"),                                                                                  // every matcher binds one node; plain declarations as "decl"
            this);

        finder->addMatcher(
            clang::ast_matchers::functionDecl(
                clang::ast_matchers::unless(clang::ast_matchers::isImplicit()),                                 // skip compiler-generated
                clang::ast_matchers::unless(clang::ast_matchers::isTemplateInstantiation()),                    // skip classes that are instantiations
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip fields nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()))))),  // an instantiated function template (local classes); so each template is reported once, from its definition
                clang::ast_matchers::unless(clang::ast_matchers::isExpansionInSystemHeader()))                  // skip system headers (incl. the STL)
                .bind("decl"),                                                                                  // every matcher binds one node; plain declarations as "decl"
            this);

        finder->addMatcher(
            clang::ast_matchers::bindingDecl(                                                                   // every structured binding name
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip bindings nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()))))),  // an instantiated function template; so each template is reported once, from its definition
                clang::ast_matchers::unless(clang::ast_matchers::isExpansionInSystemHeader()))                  // skip system headers (incl. the STL)
                .bind("decl"),                                                                                  // every matcher binds one node; plain declarations as "decl"
            this);
    }

    void Validate(const clang::NamedDecl* const decl, const clang::SourceManager& sourceManager)
    {
        const llvm::StringRef name = GetIdentifierName(decl);

        if (ContainsDoubleUnderscore(name) && IsReportingDecl(decl, sourceManager) && !m_Report.Exists(decl->getLocation().getHashValue(), Report::IncidentType::PedanticDoubleUnderscore))
        {
            diag(decl->getLocation(), "'%0' is reserved: identifiers containing '__' are reserved in every scope")
                << name;

            m_Report.IncrementErrors();
            m_Report.AddIncident(decl->getLocation().getHashValue(), Report::IncidentType::PedanticDoubleUnderscore);
        }
    }

    void check(const clang::ast_matchers::MatchFinder::MatchResult& result) override
    {
        const clang::SourceManager& sourceManager = *result.SourceManager;

        if (const clang::NamedDecl* const decl = result.Nodes.getNodeAs<clang::NamedDecl>("decl"))
        {
            Validate(decl, sourceManager);
        }
        else if (const clang::TemplateDecl* const templateDecl = result.Nodes.getNodeAs<clang::TemplateDecl>("template"))
        {
            for (const clang::NamedDecl* const templateParameter : *templateDecl->getTemplateParameters())
            {
                Validate(templateParameter, sourceManager);
            }
        }
    }

private:
    Report& m_Report;
};

class UnderscoreUpperCaseIdentifierCheck final : public clang::tidy::ClangTidyCheck
{
public:
    UnderscoreUpperCaseIdentifierCheck(llvm::StringRef name, clang::tidy::ClangTidyContext* ctx, Report& report)
        : ClangTidyCheck(name, ctx)
        , m_Report(report)
    {
    }

    void registerMatchers(clang::ast_matchers::MatchFinder* finder) override
    {
        finder->addMatcher(                                                                                     // register one matcher on the finder
            clang::ast_matchers::varDecl(                                                                       // every variable declaration (globals, locals, statics, members, parameters)
                clang::ast_matchers::unless(clang::ast_matchers::parmVarDecl()),
                clang::ast_matchers::unless(clang::ast_matchers::isImplicit()),                                 // skip compiler-generated variables (range-for __range/__begin, lambda captures)
                clang::ast_matchers::unless(clang::ast_matchers::isTemplateInstantiation()),                    // skip variables that are themselves instantiations (variable template specializations)
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip variables nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()),      // an instantiated function template
                        clang::ast_matchers::varDecl(clang::ast_matchers::isTemplateInstantiation()))))),       // an instantiated variable template; so each template is reported once, from its definition
                clang::ast_matchers::unless(clang::ast_matchers::isExpansionInSystemHeader()))
                .bind("decl"),                                                                                  // every matcher binds one node; plain declarations as "decl"
            this);

        finder->addMatcher(                                                                                     // register one matcher on the finder
            clang::ast_matchers::parmVarDecl(                                                                   // every variable declaration (globals, locals, statics, members, parameters)
                clang::ast_matchers::unless(clang::ast_matchers::isImplicit()),                                 // skip compiler-generated variables (range-for __range/__begin, lambda captures)
                clang::ast_matchers::unless(clang::ast_matchers::isTemplateInstantiation()),                    // skip variables that are themselves instantiations (variable template specializations)
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip variables nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()),      // an instantiated function template
                        clang::ast_matchers::varDecl(clang::ast_matchers::isTemplateInstantiation()))))),       // an instantiated variable template; so each template is reported once, from its definition
                clang::ast_matchers::unless(clang::ast_matchers::isExpansionInSystemHeader()))                  // skip system headers (incl. the STL)
                .bind("decl"),                                                                                  // every matcher binds one node; plain declarations as "decl"
            this);

        finder->addMatcher(                                                                                     // register one matcher on the finder
            clang::ast_matchers::fieldDecl(                                                                     // every non-static data member (incl. bit-fields)
                clang::ast_matchers::unless(clang::ast_matchers::isImplicit()),                                 // skip compiler-generated fields (lambda capture fields, anonymous struct/union members)
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip fields nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()))))),  // an instantiated function template (local classes); so each template is reported once, from its definition
                clang::ast_matchers::unless(clang::ast_matchers::isExpansionInSystemHeader()))                  // skip system headers (incl. the STL)
                .bind("decl"),                                                                                  // every matcher binds one node; plain declarations as "decl"
            this);                                                                                              // this check receives the matches in check()

        finder->addMatcher(
            clang::ast_matchers::classTemplateDecl(
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip fields nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()))))),  // an instantiated function template (local classes); so each template is reported once, from its definition
                clang::ast_matchers::unless(clang::ast_matchers::isExpansionInSystemHeader()))                  // skip system headers (incl. the STL)
                .bind("template"),                                                                              // templates as "template", for their template parameters
            this);

        finder->addMatcher(
            clang::ast_matchers::functionTemplateDecl(
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip fields nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()))))),  // an instantiated function template (local classes); so each template is reported once, from its definition
                clang::ast_matchers::unless(clang::ast_matchers::isExpansionInSystemHeader()))                  // skip system headers (incl. the STL)
                .bind("template"),                                                                              // templates as "template", for their template parameters
            this);

        finder->addMatcher(
            clang::ast_matchers::cxxRecordDecl(
                clang::ast_matchers::unless(clang::ast_matchers::isImplicit()),                                 // skip compiler-generated
                clang::ast_matchers::unless(clang::ast_matchers::isTemplateInstantiation()),                    // skip classes that are instantiations
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip fields nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()))))),  // an instantiated function template (local classes); so each template is reported once, from its definition
                clang::ast_matchers::unless(clang::ast_matchers::isExpansionInSystemHeader()))                  // skip system headers (incl. the STL)
                .bind("decl"),                                                                                  // every matcher binds one node; plain declarations as "decl"
            this);

        finder->addMatcher(
            clang::ast_matchers::functionDecl(
                clang::ast_matchers::unless(clang::ast_matchers::isImplicit()),                                 // skip compiler-generated
                clang::ast_matchers::unless(clang::ast_matchers::isTemplateInstantiation()),                    // skip classes that are instantiations
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip fields nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()))))),  // an instantiated function template (local classes); so each template is reported once, from its definition
                clang::ast_matchers::unless(clang::ast_matchers::isExpansionInSystemHeader()))                  // skip system headers (incl. the STL)
                .bind("decl"),                                                                                  // every matcher binds one node; plain declarations as "decl"
            this);

        finder->addMatcher(
            clang::ast_matchers::bindingDecl(                                                                   // every structured binding name
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip bindings nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()))))),  // an instantiated function template; so each template is reported once, from its definition
                clang::ast_matchers::unless(clang::ast_matchers::isExpansionInSystemHeader()))                  // skip system headers (incl. the STL)
                .bind("decl"),                                                                                  // every matcher binds one node; plain declarations as "decl"
            this);
    }

    void Validate(const clang::NamedDecl* const decl, const clang::SourceManager& sourceManager)
    {
        const llvm::StringRef name = GetIdentifierName(decl);

        // Names containing '__' are reported by DoubleUnderscoreIdentifierCheck.
        if (StartsWithUnderscoreUppercase(name) && !ContainsDoubleUnderscore(name) && IsReportingDecl(decl, sourceManager) && !m_Report.Exists(decl->getLocation().getHashValue(), Report::IncidentType::PedanticUnderscoreUppercase))
        {
            diag(decl->getLocation(), "'%0' is reserved: identifiers beginning with '_' followed by an uppercase letter are reserved in every scope; consider '%1'")
                << name << name.substr(name.find_first_not_of('_'));

            m_Report.IncrementErrors();
            m_Report.AddIncident(decl->getLocation().getHashValue(), Report::IncidentType::PedanticUnderscoreUppercase);
        }
    }

    void check(const clang::ast_matchers::MatchFinder::MatchResult& result) override
    {
        const clang::SourceManager& sourceManager = *result.SourceManager;

        if (const clang::NamedDecl* const decl = result.Nodes.getNodeAs<clang::NamedDecl>("decl"))
        {
            Validate(decl, sourceManager);
        }
        else if (const clang::TemplateDecl* const templateDecl = result.Nodes.getNodeAs<clang::TemplateDecl>("template"))
        {
            for (const clang::NamedDecl* const templateParameter : *templateDecl->getTemplateParameters())
            {
                Validate(templateParameter, sourceManager);
            }
        }
    }

private:
    Report& m_Report;
};

class GlobalVariableCheck final : public clang::tidy::ClangTidyCheck
{
public:
    GlobalVariableCheck(llvm::StringRef name, clang::tidy::ClangTidyContext* ctx, Report& report)
        : ClangTidyCheck(name, ctx)
        , m_Report(report)
    {
    }

    void registerMatchers(clang::ast_matchers::MatchFinder* finder) override
    {
        finder->addMatcher(
            clang::ast_matchers::varDecl(
                clang::ast_matchers::hasDeclContext(clang::ast_matchers::anyOf(clang::ast_matchers::translationUnitDecl(), clang::ast_matchers::namespaceDecl())),
                clang::ast_matchers::isDefinition(), // skip 'extern int x;' declarations
                clang::ast_matchers::unless(clang::ast_matchers::isImplicit()),
                clang::ast_matchers::unless(clang::ast_matchers::isTemplateInstantiation()),                    // skip variable template instantiations; the template is reported once
                clang::ast_matchers::unless(clang::ast_matchers::isExpansionInSystemHeader()))                  // skip system headers (incl. the STL)
                .bind("decl"),
            this);

        finder->addMatcher(
            clang::ast_matchers::cxxRecordDecl(
                clang::ast_matchers::unless(clang::ast_matchers::isImplicit()),                                 // skip compiler-generated
                clang::ast_matchers::unless(clang::ast_matchers::isTemplateInstantiation()),                    // skip classes that are instantiations
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip fields nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()))))),  // an instantiated function template (local classes); so each template is reported once, from its definition
                clang::ast_matchers::unless(clang::ast_matchers::isExpansionInSystemHeader()))                  // skip system headers (incl. the STL)
                .bind("decl"),
            this);

        finder->addMatcher(
            clang::ast_matchers::functionDecl(
                clang::ast_matchers::unless(clang::ast_matchers::isImplicit()),                                 // skip compiler-generated
                clang::ast_matchers::unless(clang::ast_matchers::isTemplateInstantiation()),                    // skip classes that are instantiations
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip fields nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()))))),  // an instantiated function template (local classes); so each template is reported once, from its definition
                clang::ast_matchers::unless(clang::ast_matchers::isExpansionInSystemHeader()))                  // skip system headers (incl. the STL)
                .bind("decl"),                                                                                  // every matcher binds one node; plain declarations as "decl"
            this);

        finder->addMatcher(
            clang::ast_matchers::bindingDecl(                                                                   // every structured binding name
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip bindings nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()))))),  // an instantiated function template; so each template is reported once, from its definition
                clang::ast_matchers::unless(clang::ast_matchers::isExpansionInSystemHeader()))                  // skip system headers (incl. the STL)
                .bind("decl"),                                                                                  // every matcher binds one node; plain declarations as "decl"
            this);
    }

    void Validate(const clang::NamedDecl* const decl, const clang::SourceManager& sourceManager)
    {
        const llvm::StringRef name = GetIdentifierName(decl);

        // Only names declared in the global namespace (extern "C" blocks are transparent). Names containing '__' or
        // starting with '_' and an uppercase letter are reserved everywhere and reported by the stricter checks.
        if (name.starts_with("_") && !ContainsDoubleUnderscore(name) && !StartsWithUnderscoreUppercase(name) && decl->getDeclContext()->getRedeclContext()->isTranslationUnit() && IsReportingDecl(decl, sourceManager) && !m_Report.Exists(decl->getLocation().getHashValue(), Report::IncidentType::PedanticUnderscoreGlobal))
        {
            diag(decl->getLocation(), "'%0' is reserved: identifiers beginning with '_' are reserved in the global namespace")
                << name;

            m_Report.IncrementErrors();
            m_Report.AddIncident(decl->getLocation().getHashValue(), Report::IncidentType::PedanticUnderscoreGlobal);
        }
    }

    void check(const clang::ast_matchers::MatchFinder::MatchResult& result) override
    {
        const clang::SourceManager& sourceManager = *result.SourceManager;

        if (const clang::NamedDecl* const decl = result.Nodes.getNodeAs<clang::NamedDecl>("decl"))
        {
            Validate(decl, sourceManager);
        }
    }

private:
    Report& m_Report;
};

class PedanticModule final : public clang::tidy::ClangTidyModule
{
public:
    explicit PedanticModule(Report& report)
        : m_Report(report)
    {
    }

    template <class TCheck>
    void RegisterCheckFactory(llvm::StringRef checkName, clang::tidy::ClangTidyCheckFactories& factory)
    {
        factory.registerCheckFactory(checkName, [&report = m_Report](llvm::StringRef name, clang::tidy::ClangTidyContext* context) { return std::make_unique<TCheck>(name, context, report); });
    }

    void addCheckFactories(clang::tidy::ClangTidyCheckFactories& factory) override
    {
        RegisterCheckFactory<GlobalVariableCheck>("cppward-pedantic-global-naming", factory);
        RegisterCheckFactory<UnderscoreUpperCaseIdentifierCheck>("cppward-pedantic-underscore-uppercase-naming", factory);
        RegisterCheckFactory<DoubleUnderscoreIdentifierCheck>("cppward-pedantic-identifier-naming", factory);
    }

private:
    Report& m_Report;
};

} // namespace CppWard

// Declared simply to silence wearnings/errors from clang about any unknown parameters;
static llvm::cl::opt<bool> g_VerboseOpt("verbose", llvm::cl::desc("Print the arguments passed to clang-tidy"), llvm::cl::init(false)); // NOLINT(cert-err58-cpp, bugprone-throwing-static-initialization)
static llvm::cl::opt<std::string> g_ReportOpt("report", llvm::cl::desc("Outputs a json report to the given path"), llvm::cl::init(std::string{})); // NOLINT(cert-err58-cpp, bugprone-throwing-static-initialization)

int main(int argc, const char** argv)
{
    try
    {
        // First, and only once: on Windows it replaces argc/argv with the UTF-8 process command line,
        // so arguments are added after it. The vendored driver (clang/tidymain.cpp) does not construct it.
        const llvm::InitLLVM initLlvm(argc, argv);

        constexpr const char* checksArgument = "--checks=cppward-*";

        std::vector<const char*> args(argv, argv + argc);

        // Options end at "--"; what follows goes to the compiler. -checks may occur only once, so the
        // cppward checks are added only when the caller did not choose checks.
        const std::vector<const char*>::const_iterator firstOption = args.empty() ? args.cend() : args.cbegin() + 1;
        const std::vector<const char*>::const_iterator optionsEnd = std::find_if(firstOption, args.cend(), [](const char* val) { return std::string_view{ val } == "--"; });
        const bool hasChecks = std::any_of(firstOption, optionsEnd, [](const char* val) { const std::string_view arg{ val }; return arg.starts_with("-checks") || arg.starts_with("--checks"); });

        if (!hasChecks)
        {
            // Straight after the program name, so it stays before "--".
            args.insert(firstOption, checksArgument);
        }

        const bool verbose = std::any_of(args.begin(), args.end(), [](const char* val) { return strcmp(val, "--verbose") == 0 || strcmp(val, "-verbose") == 0; });
        if (verbose)
        {
            for (std::size_t i = 0; i < args.size(); ++i)
            {
                llvm::errs() << i << ": [" << args[i] << "]" << CppWard::Endl;
            }
        }

        CppWard::Report report; // NOLINT(misc-const-correctness): bound to the registry's Report& member

        const CppWard::ClangTidyModuleRegistry<CppWard::PedanticModule, CppWard::Report&> cppwardPedantic("cppward-pedantic", "Pedantic checks.", report);

        const int returnVal = CppWard::TidyMain(static_cast<int>(args.size()), args.data());

        if (!g_ReportOpt.empty())
        {
            const std::filesystem::path path{ std::filesystem::weakly_canonical(g_ReportOpt.getValue()) };

            std::filesystem::create_directories(path.parent_path());

            std::ofstream file(path, std::ios::out);
            if (file.is_open())
            {
                nlohmann::json json;

                const std::chrono::zoned_time now = std::chrono::zoned_time{ std::chrono::current_zone(), std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now()) };
                json["date"] = std::format("{:%Y/%m/%d %H:%M:%S}", now);
                json["total_issues"] = report.GetNumErrors();

                file << json.dump(4) << std::endl; // NOLINT(performance-avoid-endl)
            }
            else
            {
                llvm::errs() << "Could not open \"" << path.string() << "\" for writing." << CppWard::Endl;
            }
        }

        return returnVal;
    }
    catch (const std::exception& ex)
    {
        llvm::errs() << ex.what() << CppWard::Endl;
        return -1;
    }
}
