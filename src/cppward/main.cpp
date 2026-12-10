// Copyright (c) 2026 Michael Filion
// This code is licensed under the MIT License (MIT).
// SPDX-License-Identifier: MIT

#include <clang/clangtidymoduleregistry.hpp>
#include <reporting/report.hpp>

#include <clang/ASTMatchers/ASTMatchers.h>
#include <clang-tidy/ClangTidyModule.h>
#include <clang-tidy/ClangTidyCheck.h>
#include <clang-tidy/tool/ClangTidyMain.h>
#include <llvm/Support/CommandLine.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <format>
#include <fstream>
#include <limits>
#include <sstream>
#include <vector>

#include <iostream>

namespace CppWard
{
#ifdef _WIN32
constexpr std::string_view Endl{ "\r\n" };
#else
constexpr std::string_view Endl{ "\n" };
#endif

class DoubleUnderscoreIdentifierCheck final : public clang::tidy::ClangTidyCheck
{
public:
    DoubleUnderscoreIdentifierCheck(llvm::StringRef Name, clang::tidy::ClangTidyContext* Ctx, Report& report)
        : ClangTidyCheck(Name, Ctx)
        , m_Report(report)
    {
    }

    void registerMatchers(clang::ast_matchers::MatchFinder* Finder) override
    {
        Finder->addMatcher(                                                                                     // register one matcher on the finder
            clang::ast_matchers::varDecl(                                                                       // every variable declaration (globals, locals, statics, members, parameters)
                clang::ast_matchers::unless(clang::ast_matchers::isImplicit()),                                 // skip compiler-generated variables (range-for __range/__begin, lambda captures)
                clang::ast_matchers::unless(clang::ast_matchers::isTemplateInstantiation()),                    // skip variables that are themselves instantiations (variable template specializations)
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip variables nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()),      // an instantiated function template
                        clang::ast_matchers::varDecl(clang::ast_matchers::isTemplateInstantiation()))))),       // an instantiated variable template; so each template is reported once, from its definition
                clang::ast_matchers::isExpansionInMainFile())                                                   // skip headers (incl. the STL)
                .bind("var"),                                                                                   // name the matched VarDecl "var" for getNodeAs<clang::VarDecl>("var") in check()
            this);

        Finder->addMatcher(                                                                                     // register one matcher on the finder
            clang::ast_matchers::parmVarDecl(                                                                   // every variable declaration (globals, locals, statics, members, parameters)
                clang::ast_matchers::unless(clang::ast_matchers::isImplicit()),                                 // skip compiler-generated variables (range-for __range/__begin, lambda captures)
                clang::ast_matchers::unless(clang::ast_matchers::isTemplateInstantiation()),                    // skip variables that are themselves instantiations (variable template specializations)
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip variables nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()),      // an instantiated function template
                        clang::ast_matchers::varDecl(clang::ast_matchers::isTemplateInstantiation()))))),       // an instantiated variable template; so each template is reported once, from its definition
                clang::ast_matchers::isExpansionInMainFile())                                                   // skip headers (incl. the STL)
                .bind("param"),                                                                                 // name the matched VarDecl "var" for getNodeAs<clang::VarDecl>("var") in check()
            this); 

        Finder->addMatcher(                                                                                     // register one matcher on the finder
            clang::ast_matchers::fieldDecl(                                                                     // every non-static data member (incl. bit-fields)
                clang::ast_matchers::unless(clang::ast_matchers::isImplicit()),                                 // skip compiler-generated fields (lambda capture fields, anonymous struct/union members)
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip fields nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()))))),  // an instantiated function template (local classes); so each template is reported once, from its definition
                clang::ast_matchers::isExpansionInMainFile())                                                   // skip headers (incl. the STL)
                .bind("field"),                                                                                 // name the matched FieldDecl "field" for getNodeAs<clang::FieldDecl>("field") in check()
            this);                                                                                              // this check receives the matches in check()

        Finder->addMatcher(
            clang::ast_matchers::classTemplateDecl(
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip fields nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()))))),  // an instantiated function template (local classes); so each template is reported once, from its definition
                clang::ast_matchers::isExpansionInMainFile())                                                   // skip headers (incl. the STL)
                .bind("classTemplate"),
            this);

        Finder->addMatcher(
            clang::ast_matchers::cxxRecordDecl(
                clang::ast_matchers::unless(clang::ast_matchers::isImplicit()),                                // skip compiler-generated (::ClassName)
                clang::ast_matchers::unless(clang::ast_matchers::isTemplateInstantiation()),                   // skip classes that are instantiations
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip fields nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()))))),  // an instantiated function template (local classes); so each template is reported once, from its definition
                clang::ast_matchers::isExpansionInMainFile())                                                   // skip headers (incl. the STL)
                .bind("classDefinition"),
            this);
    }

    void check(const clang::ast_matchers::MatchFinder::MatchResult& Result) override
    {
        if (const clang::VarDecl* var = Result.Nodes.getNodeAs<clang::VarDecl>("var"))
        {
            const std::string& varName = var->getQualifiedNameAsString();

            if (varName.contains("__"))
            {
                diag(var->getLocation(), "'%0' is reserved: identifiers containing '__' are reserved in every scope")
                    << varName;

                m_Report.IncrementErrors();
            }
        }
        else if (const clang::ParmVarDecl* paramVar = Result.Nodes.getNodeAs<clang::ParmVarDecl>("param"))
        {
            const std::string& varName = paramVar->getQualifiedNameAsString();

            if (varName.contains("__"))
            {
                diag(paramVar->getLocation(), "'%0' is reserved: identifiers containing '__' are reserved in every scope")
                    << varName;

                m_Report.IncrementErrors();
            }
        }
        else if (const clang::FieldDecl* field = Result.Nodes.getNodeAs<clang::FieldDecl>("field"))
        {
            const std::string& varName = field->getQualifiedNameAsString();

            if (varName.contains("__"))
            {
                diag(field->getLocation(), "'%0' is reserved: identifiers containing '__' are reserved in every scope")
                    << varName;

                m_Report.IncrementErrors();
            }
        }
        else if (const clang::ClassTemplateDecl* classTemplate = Result.Nodes.getNodeAs<clang::ClassTemplateDecl>("classTemplate"))
        {
            for (const clang::NamedDecl* const templateParameter : *classTemplate->getTemplateParameters())
            {
                llvm::StringRef templateParamName = templateParameter->getName();

                if (templateParamName.contains("__"))
                {
                    diag(templateParameter->getLocation(), "'%0' is reserved: identifiers containing '__' are reserved in every scope")
                        << templateParamName;

                    m_Report.IncrementErrors();
                }
            }
        }
        else if (const clang::CXXRecordDecl* classDeclaration = Result.Nodes.getNodeAs<clang::CXXRecordDecl>("classDefinition"))
        {
            const std::string& className = classDeclaration->getQualifiedNameAsString();

            if (className.contains("__"))
            {
                diag(classDeclaration->getLocation(), "'%0' is reserved: identifiers containing '__' are reserved in every scope")
                    << className;

                m_Report.IncrementErrors();
            }
        }
    }

private:
    Report& m_Report;
};

class UnderscoreUpperCaseIdentifierCheck final : public clang::tidy::ClangTidyCheck
{
public:
    UnderscoreUpperCaseIdentifierCheck(llvm::StringRef Name, clang::tidy::ClangTidyContext* Ctx, Report& report)
        : ClangTidyCheck(Name, Ctx)
        , m_Report(report)
    {
    }

    void registerMatchers(clang::ast_matchers::MatchFinder* Finder) override
    {
        Finder->addMatcher(                                                                                     // register one matcher on the finder
            clang::ast_matchers::varDecl(                                                                       // every variable declaration (globals, locals, statics, members, parameters)
                clang::ast_matchers::unless(clang::ast_matchers::isImplicit()),                                 // skip compiler-generated variables (range-for __range/__begin, lambda captures)
                clang::ast_matchers::unless(clang::ast_matchers::isTemplateInstantiation()),                    // skip variables that are themselves instantiations (variable template specializations)
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip variables nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()),      // an instantiated function template
                        clang::ast_matchers::varDecl(clang::ast_matchers::isTemplateInstantiation()))))),       // an instantiated variable template; so each template is reported once, from its definition
                clang::ast_matchers::isExpansionInMainFile())                                                   // skip headers (incl. the STL)
                .bind("var"),                                                                                   // name the matched VarDecl "var" for getNodeAs<clang::VarDecl>("var") in check()
            this);

        Finder->addMatcher(                                                                                     // register one matcher on the finder
            clang::ast_matchers::parmVarDecl(                                                                   // every variable declaration (globals, locals, statics, members, parameters)
                clang::ast_matchers::unless(clang::ast_matchers::isImplicit()),                                 // skip compiler-generated variables (range-for __range/__begin, lambda captures)
                clang::ast_matchers::unless(clang::ast_matchers::isTemplateInstantiation()),                    // skip variables that are themselves instantiations (variable template specializations)
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip variables nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()),      // an instantiated function template
                        clang::ast_matchers::varDecl(clang::ast_matchers::isTemplateInstantiation()))))),       // an instantiated variable template; so each template is reported once, from its definition
                clang::ast_matchers::isExpansionInMainFile())                                                   // skip headers (incl. the STL)
                .bind("param"),                                                                                 // name the matched VarDecl "var" for getNodeAs<clang::VarDecl>("var") in check()
            this); 

        Finder->addMatcher(                                                                                     // register one matcher on the finder
            clang::ast_matchers::fieldDecl(                                                                     // every non-static data member (incl. bit-fields)
                clang::ast_matchers::unless(clang::ast_matchers::isImplicit()),                                 // skip compiler-generated fields (lambda capture fields, anonymous struct/union members)
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip fields nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()))))),  // an instantiated function template (local classes); so each template is reported once, from its definition
                clang::ast_matchers::isExpansionInMainFile())                                                   // skip headers (incl. the STL)
                .bind("field"),                                                                                 // name the matched FieldDecl "field" for getNodeAs<clang::FieldDecl>("field") in check()
            this);                                                                                              // this check receives the matches in check()

        Finder->addMatcher(
            clang::ast_matchers::classTemplateDecl(
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip fields nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()))))),  // an instantiated function template (local classes); so each template is reported once, from its definition
                clang::ast_matchers::isExpansionInMainFile())                                                   // skip headers (incl. the STL)
                .bind("classTemplate"),
            this);

        Finder->addMatcher(
            clang::ast_matchers::functionTemplateDecl(
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip fields nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()))))),  // an instantiated function template (local classes); so each template is reported once, from its definition
                clang::ast_matchers::isExpansionInMainFile())                                                   // skip headers (incl. the STL)
                .bind("functionTemplate"),
            this);

        Finder->addMatcher(
            clang::ast_matchers::cxxRecordDecl(
                clang::ast_matchers::unless(clang::ast_matchers::isImplicit()),                                // skip compiler-generated
                clang::ast_matchers::unless(clang::ast_matchers::isTemplateInstantiation()),                   // skip classes that are instantiations
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip fields nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()))))),  // an instantiated function template (local classes); so each template is reported once, from its definition
                clang::ast_matchers::isExpansionInMainFile())                                                   // skip headers (incl. the STL)
                .bind("classDefinition"),
            this);
    }

    void check(const clang::ast_matchers::MatchFinder::MatchResult& Result) override
    {
        if(const clang::VarDecl* var = Result.Nodes.getNodeAs<clang::VarDecl>("global"))
        {
            const std::string& varName = var->getQualifiedNameAsString();

            if (varName.size() >= 2 && varName[0] == '_' && std::isupper(varName[1]))
            {
                diag(var->getLocation(), "'%0' is reserved: identifiers beginning with '_' followed by an uppercase letter are reserved in every scope; consider '%1'")
                    << varName << varName.substr(varName.find_first_not_of('_'));

                m_Report.IncrementErrors();
            }
        }
        else if (const clang::ParmVarDecl* paramVar = Result.Nodes.getNodeAs<clang::ParmVarDecl>("param"))
        {
            const std::string& varName = paramVar->getQualifiedNameAsString();

            if (varName.size() >= 2 && varName[0] == '_' && std::isupper(varName[1]))
            {
                diag(paramVar->getLocation(), "'%0' is reserved: identifiers beginning with '_' followed by an uppercase letter are reserved in every scope; consider '%1'")
                    << varName << varName.substr(varName.find_first_not_of('_'));

                m_Report.IncrementErrors();
            }
        }
        else if (const clang::FieldDecl* field = Result.Nodes.getNodeAs<clang::FieldDecl>("field"))
        {
            const std::string& varName = field->getQualifiedNameAsString();

            if (varName.size() >= 2 && varName[0] == '_' && std::isupper(varName[1]))
            {
                diag(field->getLocation(), "'%0' is reserved: identifiers beginning with '_' followed by an uppercase letter are reserved in every scope; consider '%1'")
                    << varName << varName.substr(varName.find_first_not_of('_'));

                m_Report.IncrementErrors();
            }
        }
        else if (const clang::ClassTemplateDecl* classTemplate = Result.Nodes.getNodeAs<clang::ClassTemplateDecl>("classTemplate"))
        {
            for (const clang::NamedDecl* const templateParameter : *classTemplate->getTemplateParameters())
            {
                llvm::StringRef templateParamName = templateParameter->getName();

                if (templateParamName.size() >= 2 && templateParamName[0] == '_' && std::isupper(templateParamName[1]))
                {
                    diag(templateParameter->getLocation(), "'%0' is reserved: identifiers beginning with '_' followed by an uppercase letter are reserved in every scope; consider '%1'")
                        << templateParamName << templateParamName.substr(templateParamName.find_first_not_of('_'));

                    m_Report.IncrementErrors();
                }
            }
        }
        else if (const clang::FunctionTemplateDecl* functionTemplate = Result.Nodes.getNodeAs<clang::FunctionTemplateDecl>("functionTemplate"))
        {
            for (const clang::NamedDecl* const templateParameter : *functionTemplate->getTemplateParameters())
            {
                llvm::StringRef templateParamName = templateParameter->getName();

                if (templateParamName.size() >= 2 && templateParamName[0] == '_' && std::isupper(templateParamName[1]))
                {
                    diag(templateParameter->getLocation(), "'%0' is reserved: identifiers beginning with '_' followed by an uppercase letter are reserved in every scope; consider '%1'")
                        << templateParamName << templateParamName.substr(templateParamName.find_first_not_of('_'));

                    m_Report.IncrementErrors();
                }
            }
        }

        else if (const clang::CXXRecordDecl* classDeclaration = Result.Nodes.getNodeAs<clang::CXXRecordDecl>("classDefinition"))
        {
            const std::string& varName = classDeclaration->getQualifiedNameAsString();

            constexpr std::string_view namespacePattern{ "::_" };

            if (varName.size() >= 2 && varName[0] == '_' && std::isupper(varName[1]))
            {
                diag(classDeclaration->getLocation(), "'%0' is reserved: identifiers beginning with '_' followed by an uppercase letter are reserved in every scope; consider '%1'")
                    << varName << varName.substr(varName.find_first_not_of('_'));

                m_Report.IncrementErrors();
            }
            else if (varName.contains(namespacePattern) && std::isupper(varName.substr(varName.find(namespacePattern), 4).back()))
            {
                diag(classDeclaration->getLocation(), "'%0' is reserved: identifiers beginning with '_' followed by an uppercase letter are reserved in every scope; consider '%1'")
                    << varName << varName.substr(varName.find_first_not_of('_'));

                m_Report.IncrementErrors();
            }
        }
    }

private:
    Report& m_Report;
};

class GlobalVariableCheck final : public clang::tidy::ClangTidyCheck
{
public:
    GlobalVariableCheck(llvm::StringRef Name, clang::tidy::ClangTidyContext* Ctx, Report& report)
        : ClangTidyCheck(Name, Ctx)
        , m_Report(report)
    {
    }

    void registerMatchers(clang::ast_matchers::MatchFinder* Finder) override
    {
        Finder->addMatcher(
            clang::ast_matchers::varDecl(
                clang::ast_matchers::hasDeclContext(clang::ast_matchers::anyOf(clang::ast_matchers::translationUnitDecl(), clang::ast_matchers::namespaceDecl())),
                clang::ast_matchers::isDefinition(), // skip 'extern int x;' declarations
                clang::ast_matchers::unless(clang::ast_matchers::isImplicit()),
                clang::ast_matchers::isExpansionInMainFile()) // skip headers (incl. the STL)
                .bind("var"),
            this);

        Finder->addMatcher(
            clang::ast_matchers::cxxRecordDecl(
                clang::ast_matchers::unless(clang::ast_matchers::isImplicit()),                                // skip compiler-generated
                clang::ast_matchers::unless(clang::ast_matchers::isTemplateInstantiation()),                   // skip classes that are instantiations
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(         // skip fields nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                 // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),     // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()))))),  // an instantiated function template (local classes); so each template is reported once, from its definition
                clang::ast_matchers::isExpansionInMainFile())                                                   // skip headers (incl. the STL)
                .bind("classDefinition"),
            this);
    }

    void check(const clang::ast_matchers::MatchFinder::MatchResult& Result) override
    {
        if(const clang::VarDecl* var = Result.Nodes.getNodeAs<clang::VarDecl>("var"))
        {
            const std::string& varName = var->getQualifiedNameAsString();

            if (varName.substr(0, 1) == "_" && varName.substr(0, 2) != "__")
            {
                diag(var->getLocation(), "'%0' is reserved: identifiers beginning with '_' are reserved in the global namespace")
                        << varName;

                m_Report.IncrementErrors();
            }
        }
        else if (const clang::CXXRecordDecl* classDeclaration = Result.Nodes.getNodeAs<clang::CXXRecordDecl>("classDefinition"))
        {
            const std::string& className = classDeclaration->getQualifiedNameAsString();

            if (className.substr(0, 1) == "_" && className.substr(0, 2) != "__")
            {
                diag(classDeclaration->getLocation(), "'%0' is reserved: identifiers beginning with '_' are reserved in the global namespace")
                    << className;

                m_Report.IncrementErrors();
            }
        }
    }

private:
    Report& m_Report;
};

class PedanticModule final : public clang::tidy::ClangTidyModule 
{
public:
    PedanticModule(Report& report)
        : m_Report(report)
    {
    }

    template<class TCheck>
    void registerCheckFactory(llvm::StringRef checkName, clang::tidy::ClangTidyCheckFactories& factory)
    {
        factory.registerCheckFactory(checkName,
                                    [&report = m_Report](llvm::StringRef Name, clang::tidy::ClangTidyContext* Context) 
                                    {
                                         return std::make_unique<TCheck>(Name, Context, report);
                                    });
    }

    void addCheckFactories(clang::tidy::ClangTidyCheckFactories& factory) override
    {
        registerCheckFactory<GlobalVariableCheck>("cppward-pedantic-global-naming", factory);
        registerCheckFactory<UnderscoreUpperCaseIdentifierCheck>("cppward-pedantic-underscore-uppercase-naming", factory);
        registerCheckFactory<DoubleUnderscoreIdentifierCheck>("cppward-pedantic-identifier-naming", factory);
    }

private:
    Report& m_Report;
};

} // namespace CppWard

//static clang::tidy::ClangTidyModuleRegistry::Add<CppWard::PedanticModule> X("cppward-pedantic", "Pedantic checks.");

static llvm::cl::opt<bool> Verbose("verbose", llvm::cl::desc("Print the arguments passed to clang-tidy"), llvm::cl::init(false));
static llvm::cl::opt<std::string> Report("report", llvm::cl::desc("Outputs a json report to the given path"), llvm::cl::init(std::string{}));

int main(int argc, const char** argv)
{
    if (Verbose.getValue())
    {
        for (int i = 0; i < argc; ++i)
        {
            llvm::errs() << i << ": [" << argv[i] << "]" << CppWard::Endl;
        }
    }

    CppWard::Report report;

    CppWard::ClangTidyModuleRegistry<CppWard::PedanticModule, CppWard::Report&> cppwardPedantic("cppward-pedantic", "Pedantic checks.", report);

    const int returnVal = clang::tidy::clangTidyMain(argc, argv);

    if (!Report.empty())
    {
        const std::filesystem::path path{ std::filesystem::weakly_canonical(Report.getValue()) };

        std::filesystem::create_directories(path.parent_path());

        std::ofstream file(path, std::ios::out);
        if (file.is_open())
        {
            nlohmann::json json;

            const std::chrono::zoned_time now = std::chrono::zoned_time{ std::chrono::current_zone(), std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now()) };
            json["date"] = std::format("{:%Y/%m/%d %H:%M:%S}", now);
            json["total_issues"] = report.GetNumErrors();

            file << json.dump(4) << std::endl;
        }
        else
        {
            llvm::errs() << "Could not open \"" << path.string() << "\" for writing." << CppWard::Endl;
        }
    }

    return returnVal;
}
