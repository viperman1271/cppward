// Copyright (c) 2026 Michael Filion
// This code is licensed under the MIT License (MIT).
// SPDX-License-Identifier: MIT

#include <clang/ASTMatchers/ASTMatchers.h>
#include <clang-tidy/ClangTidyModule.h>
#include <clang-tidy/ClangTidyCheck.h>
#include <clang-tidy/tool/ClangTidyMain.h>
#include <llvm/Support/CommandLine.h>

#include <algorithm>
#include <limits>
#include <sstream>
#include <vector>

#include <iostream>

bool __helllo = false;

namespace CppWard
{
#ifdef _WIN32
constexpr std::string_view Endl{ "\r\n" };
#else
constexpr std::string_view Endl{ "\n" };
#endif

class DoubleUnderscoreIdentifierCheck : public clang::tidy::ClangTidyCheck
{
public:
    DoubleUnderscoreIdentifierCheck(llvm::StringRef Name, clang::tidy::ClangTidyContext* Ctx)
        : ClangTidyCheck(Name, Ctx)
    {
    }

    void registerMatchers(clang::ast_matchers::MatchFinder* Finder) override
    {
//         Finder->addMatcher(
//             clang::ast_matchers::varDecl(
//                 clang::ast_matchers::unless(clang::ast_matchers::isImplicit()),
//                 clang::ast_matchers::unless(clang::ast_matchers::isInTemplateInstantiation()),
//                 clang::ast_matchers::isExpansionInMainFile()) // skip headers (incl. the STL)
//                 .bind("var"),
//             this);

//         Finder->addMatcher(                                                     // register one matcher on the finder
//             clang::ast_matchers::declaratorDecl(                                // declarations with a declarator: the base of both VarDecl and FieldDecl
//                 clang::ast_matchers::anyOf(                                     // either of:
//                     clang::ast_matchers::varDecl(),                             // a variable (globals, locals, statics, static members, parameters)
//                     clang::ast_matchers::fieldDecl()),                          // a non-static data member (incl. bit-fields)
//                 clang::ast_matchers::unless(clang::ast_matchers::isImplicit()), // skip compiler-generated ones (range-for __range/__begin, lambda capture fields, anonymous union members)
//                 clang::ast_matchers::isExpansionInMainFile())                   // skip headers (incl. the STL)
//                 .bind("var"),                                                   // name the match "var"; fetch it as a DeclaratorDecl in check()
//             this);                                                              // this check receives the matches in check()

        Finder->addMatcher(                                                                                 // register one matcher on the finder
            clang::ast_matchers::varDecl(                                                                   // every variable declaration (globals, locals, statics, members, parameters)
                clang::ast_matchers::unless(clang::ast_matchers::isImplicit()),                             // skip compiler-generated variables (range-for __range/__begin, lambda captures)
                clang::ast_matchers::unless(clang::ast_matchers::isTemplateInstantiation()),                // skip variables that are themselves instantiations (variable template specializations)
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(     // skip variables nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                             // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()), // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()),  // an instantiated function template
                        clang::ast_matchers::varDecl(clang::ast_matchers::isTemplateInstantiation()))))),   // an instantiated variable template; so each template is reported once, from its definition
                clang::ast_matchers::isExpansionInMainFile())                                               // skip headers (incl. the STL)
                .bind("var"),                                                                               // name the matched VarDecl "var" for getNodeAs<clang::VarDecl>("var") in check()
            this); 

        Finder->addMatcher(                                                                                    // register one matcher on the finder
            clang::ast_matchers::fieldDecl(                                                                    // every non-static data member (incl. bit-fields)
                clang::ast_matchers::unless(clang::ast_matchers::isImplicit()),                                // skip compiler-generated fields (lambda capture fields, anonymous struct/union members)
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(        // skip fields nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                                // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()),    // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()))))), // an instantiated function template (local classes); so each template is reported once, from its definition
                clang::ast_matchers::isExpansionInMainFile())                                                  // skip headers (incl. the STL)
                .bind("field"),                                                                                // name the matched FieldDecl "field" for getNodeAs<clang::FieldDecl>("field") in check()
            this);                                                                                             // this check receives the matches in check()

        Finder->addMatcher(
            clang::ast_matchers::classTemplateDecl(
                )
                .bind("classTemplate"),
            this);

        /*
        Finder->addMatcher(                                                                                 // register one matcher on the finder
            clang::ast_matchers::declaratorDecl(                                                            // declarations with a declarator: the base of both VarDecl and FieldDecl
                clang::ast_matchers::anyOf(                                                                 // either of:
                    clang::ast_matchers::varDecl(),                                                         // a variable (globals, locals, statics, static members, parameters)
                    clang::ast_matchers::fieldDecl()),                                                      // every variable declaration (globals, locals, statics, members, parameters)
                clang::ast_matchers::unless(clang::ast_matchers::isImplicit()),                             // skip compiler-generated variables (range-for __range/__begin, lambda captures)
                clang::ast_matchers::unless(clang::ast_matchers::isTemplateInstantiation()),                // skip variables that are themselves instantiations (variable template specializations)
                clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(     // skip variables nested inside any declaration that is...
                    clang::ast_matchers::anyOf(                                                             // ...any one of:
                        clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()), // an instantiated class template
                        clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()),  // an instantiated function template
                        clang::ast_matchers::varDecl(clang::ast_matchers::isTemplateInstantiation()))))),   // an instantiated variable template; so each template is reported once, from its definition
                clang::ast_matchers::isExpansionInMainFile())                                               // skip headers (incl. the STL)
                .bind("var"),                                                                               // name the matched VarDecl "var" for getNodeAs<clang::VarDecl>("var") in check()
            this);                                                                                          // this check receives the matches in check()
            */

//         Finder->addMatcher(                                                                                 // register one matcher on the finder
//             clang::ast_matchers::varDecl(                                                                   // every variable declaration (globals, locals, statics, members, parameters)
//                 clang::ast_matchers::unless(clang::ast_matchers::isImplicit()),                             // skip compiler-generated variables (range-for __range/__begin, lambda captures)
//                 clang::ast_matchers::unless(clang::ast_matchers::isTemplateInstantiation()),                // skip variables that are themselves instantiations (variable template specializations)
//                 clang::ast_matchers::unless(clang::ast_matchers::hasAncestor(clang::ast_matchers::decl(     // skip variables nested inside any declaration that is...
//                     clang::ast_matchers::anyOf(                                                             // ...any one of:
//                         clang::ast_matchers::cxxRecordDecl(clang::ast_matchers::isTemplateInstantiation()), // an instantiated class template
//                         clang::ast_matchers::functionDecl(clang::ast_matchers::isTemplateInstantiation()),  // an instantiated function template
//                         clang::ast_matchers::varDecl(clang::ast_matchers::isTemplateInstantiation()))))),   // an instantiated variable template; so each template is reported once, from its definition
//                 clang::ast_matchers::isExpansionInMainFile())                                               // skip headers (incl. the STL)
//                 .bind("var"),                                                                               // name the matched VarDecl "var" for getNodeAs<clang::VarDecl>("var") in check()
//             this);                                                                                          // this check receives the matches in check()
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
            }
        }
        else if (const clang::FieldDecl* field = Result.Nodes.getNodeAs<clang::FieldDecl>("field"))
        {
            const std::string& varName = field->getQualifiedNameAsString();

            if (varName.contains("__"))
            {
                diag(field->getLocation(), "'%0' is reserved: identifiers containing '__' are reserved in every scope")
                    << varName;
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
                }
            }
        }
    }
};

class GlobalVariableCheck : public clang::tidy::ClangTidyCheck
{
public:
    GlobalVariableCheck(llvm::StringRef Name, clang::tidy::ClangTidyContext* Ctx)
        : ClangTidyCheck(Name, Ctx)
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
                .bind("global"),
            this);
    }

    void check(const clang::ast_matchers::MatchFinder::MatchResult& Result) override
    {
        const clang::VarDecl* var = Result.Nodes.getNodeAs<clang::VarDecl>("global");
        const std::string& varName = var->getQualifiedNameAsString();

        if (varName.substr(0, 1) == "_" && varName.substr(0, 2) != "__")
        {
            if (varName.size() >= 2 && std::isupper(varName[1]))
            {
                //TODO: Move this to a new check. This will simplify the checks
                diag(var->getLocation(), "'%0' is reserved: identifiers beginning with '_' followed by an uppercase letter are reserved in every scope; consider '%1'")
                    << varName << varName.substr(varName.find_first_not_of('_'));
            }
            else
            {
                diag(var->getLocation(), "'%0' is reserved: identifiers beginning with '_' are reserved in the global namespace")
                    << varName;
            }
        }
    }
};

class PedanticModule : public clang::tidy::ClangTidyModule 
{
public:
    void addCheckFactories(clang::tidy::ClangTidyCheckFactories& F) override
    {
        F.registerCheck<GlobalVariableCheck>("cppward-pedantic-global-naming");
        F.registerCheck<DoubleUnderscoreIdentifierCheck>("cppward-pedantic-variable-naming");
    }
};

} // namespace CppWard

static clang::tidy::ClangTidyModuleRegistry::Add<CppWard::PedanticModule> X("cppward-pedantic", "Pedantic checks.");

static llvm::cl::opt<bool> Verbose("verbose", llvm::cl::desc("Print the arguments passed to clang-tidy"), llvm::cl::init(false));

int main(int argc, const char** argv)
{
    if (argc == 0)
    {
        llvm::errs() << "No arguments" << CppWard::Endl;
    }

    std::vector<const char*> args(argv, argv + argc);
    //args.insert(args.begin() + 1, "-checks=-*,cppward-*");

    // Simple command line argument parsing here - we just want to find verbose. If we need this expanded in the future, use something else
    const bool verbose = std::any_of(args.begin(), args.end(), [](const char* val) { return strcmp(val, "--verbose") == 0 || strcmp(val, "-verbose") == 0; });

    constexpr size_t maxArgs = std::numeric_limits<int>::max();
    if (args.size() > maxArgs)
    {
        llvm::errs() << "Too many arguments [" << args.size() << ", max: " << maxArgs << "]" << CppWard::Endl;
        return -1;
    }

//     if (verbose)
//     {
//         std::erase_if(args, [](const char* val) { return strcmp(val, "--verbose") == 0 || strcmp(val, "-verbose") == 0; });
//     }

    argc = static_cast<int>(args.size());
    argv = args.data();

    if (verbose)
    {
        for (int i = 0; i < argc; ++i)
        {
            llvm::errs() << i << ": [" << argv[i] << "]" << CppWard::Endl;
        }
    }

    return clang::tidy::clangTidyMain(argc, argv);
}
