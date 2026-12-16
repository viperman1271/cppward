// Copyright (c) 2026 Michael Filion
// This code is licensed under the MIT License (MIT).
// SPDX-License-Identifier: MIT

#include "pedantic.hpp"

#include <array>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

// Reserved identifier cases, grouped by scope. See pedantic.hpp for the rules the expected
// results follow and for the cases declared in the header.
//
// Shapes: _lower, _Upper, __lead, middle__, trail__, ok. Names are unique across scopes so that no
// case hides another.

// =============================================================================================
// Macros: a macro ignores scope, so it can replace a name in the global namespace
// =============================================================================================

#define _macroLower 1   // macro : reserved
#define _MACRO_UPPER 2  // macro : reserved
#define __MACRO_LEAD 3  // macro : reserved
#define MACRO__MIDDLE 4 // macro : reserved
#define MACRO_TRAIL__ 5 // macro : reserved
#define MACRO_OK 6      // macro : ok

// =============================================================================================
// Global namespace
// =============================================================================================

// variables
int _globalLower = 0;            // global variable : reserved
std::string _GlobalUpper{};      // global variable : reserved
std::vector<int> __globalLead{}; // global variable : reserved
double global__Middle = 0.0;     // global variable : reserved
bool globalTrail__ = false;      // global variable : reserved
int globalOk = 0;                // global variable : ok
int _ = 0;                       // global variable : reserved

// constants
const int _GLOBAL_CONSTANT_UPPER = 1;  // global constant : reserved
const int _globalConstantLower = 1;    // global constant : reserved
const int __GLOBAL_CONSTANT_LEAD = 1;  // global constant : reserved
const int GLOBAL__CONSTANT_MIDDLE = 1; // global constant : reserved
const int GLOBAL_CONSTANT_TRAIL__ = 1; // global constant : reserved
const int GLOBAL_CONSTANT_OK = 1;      // global constant : ok

// constexpr variables
constexpr int _constexprLower = 2;   // constexpr variable : reserved
constexpr int _ConstexprUpper = 2;   // constexpr variable : reserved
constexpr int __constexprLead = 2;   // constexpr variable : reserved
constexpr int constexpr__Middle = 2; // constexpr variable : reserved
constexpr int constexprTrail__ = 2;  // constexpr variable : reserved
constexpr int CONSTEXPR_OK = 2;      // constexpr variable : ok

// static variables (internal linkage, still in the global namespace)
static int _staticLower = 0;   // static global variable : reserved
static int _StaticUpper = 0;   // static global variable : reserved
static int __staticLead = 0;   // static global variable : reserved
static int static__Middle = 0; // static global variable : reserved
static int staticTrail__ = 0;  // static global variable : reserved
static int staticOk = 0;       // static global variable : ok

// thread_local variables
thread_local int _threadLower = 0;   // thread_local global variable : reserved
thread_local int _ThreadUpper = 0;   // thread_local global variable : reserved
thread_local int __threadLead = 0;   // thread_local global variable : reserved
thread_local int thread__Middle = 0; // thread_local global variable : reserved
thread_local int threadTrail__ = 0;  // thread_local global variable : reserved
thread_local int threadOk = 0;       // thread_local global variable : ok

// structured bindings
auto [_bindingLower,   // global structured binding : reserved
      _BindingUpper,   // global structured binding : reserved
      __bindingLead,   // global structured binding : reserved
      binding__Middle, // global structured binding : reserved
      bindingTrail__,  // global structured binding : reserved
      bindingOk] =     // global structured binding : ok
    std::tuple<int, std::string, double, bool, char, int>{ 1, "two", 3.0, true, 'c', 6 };

// functions
int _functionLower() // function : reserved
{
    return 1;
}

int _FunctionUpper() // function : reserved
{
    return 1;
}

int __functionLead() // function : reserved
{
    return 1;
}

int function__Middle() // function : reserved
{
    return 1;
}

int functionTrail__() // function : reserved
{
    return 1;
}

int FunctionOk() // function : ok
{
    return 1;
}

// class names
class _classLower // class : reserved
{
};

class _ClassUpper // class : reserved
{
};

class __classLead // class : reserved
{
};

class Class__Middle // class : reserved
{
};

class ClassTrail__ // class : reserved
{
};

class ClassOk // class : ok
{
};

// struct names
struct _structLower // struct : reserved
{
    int Value{};
};

struct _StructUpper // struct : reserved
{
    int Value{};
};

struct __structLead // struct : reserved
{
    int Value{};
};

struct Struct__Middle // struct : reserved
{
    int Value{};
};

struct StructTrail__ // struct : reserved
{
    int Value{};
};

struct StructOk // struct : ok
{
    int Value{};
};

// union names
union _unionLower // union : reserved
{
    int Integer;
    float Real;
};

union _UnionUpper // union : reserved
{
    int Integer;
    float Real;
};

union __unionLead // union : reserved
{
    int Integer;
    float Real;
};

union Union__Middle // union : reserved
{
    int Integer;
    float Real;
};

union UnionTrail__ // union : reserved
{
    int Integer;
    float Real;
};

union UnionOk // union : ok
{
    int Integer;
    float Real;
};

// plain enum names
enum _enumLower // enum : reserved
{
    EnumLowerValue // enumerator : ok
};

enum _EnumUpper // enum : reserved
{
    EnumUpperValue // enumerator : ok
};

enum __enumLead // enum : reserved
{
    EnumLeadValue // enumerator : ok
};

enum Enum__Middle // enum : reserved
{
    EnumMiddleValue // enumerator : ok
};

enum EnumTrail__ // enum : reserved
{
    EnumTrailValue // enumerator : ok
};

// plain enum enumerators land in the global namespace
enum EnumOk // enum : ok
{
    _enumeratorLower,   // global enumerator : reserved
    _EnumeratorUpper,   // global enumerator : reserved
    __enumeratorLead,   // global enumerator : reserved
    enumerator__Middle, // global enumerator : reserved
    enumeratorTrail__,  // global enumerator : reserved
    EnumeratorOk        // global enumerator : ok
};

// enum class names
enum class _scopedEnumLower // enum class : reserved
{
    Value // enumerator : ok
};

enum class _ScopedEnumUpper // enum class : reserved
{
    Value // enumerator : ok
};

enum class __scopedEnumLead // enum class : reserved
{
    Value // enumerator : ok
};

enum class ScopedEnum__Middle // enum class : reserved
{
    Value // enumerator : ok
};

enum class ScopedEnumTrail__ // enum class : reserved
{
    Value // enumerator : ok
};

// enum class enumerators stay in the enum's scope
enum class ScopedEnumOk // enum class : ok
{
    _scopedEnumeratorLower,   // scoped enumerator : ok
    _ScopedEnumeratorUpper,   // scoped enumerator : reserved
    __scopedEnumeratorLead,   // scoped enumerator : reserved
    scopedEnumerator__Middle, // scoped enumerator : reserved
    scopedEnumeratorTrail__,  // scoped enumerator : reserved
    ScopedEnumeratorOk,       // scoped enumerator : ok
    _                         // scoped enumerator : ok
};

// typedef names
typedef int _typedefLower;   // typedef : reserved
typedef int _TypedefUpper;   // typedef : reserved
typedef int __typedefLead;   // typedef : reserved
typedef int Typedef__Middle; // typedef : reserved
typedef int TypedefTrail__;  // typedef : reserved
typedef int TypedefOk;       // typedef : ok

// alias names
using _aliasLower = std::string;   // type alias : reserved
using _AliasUpper = std::string;   // type alias : reserved
using __aliasLead = std::string;   // type alias : reserved
using Alias__Middle = std::string; // type alias : reserved
using AliasTrail__ = std::string;  // type alias : reserved
using AliasOk = std::string;       // type alias : ok

// concept names
template <typename T>
concept _conceptLower = std::is_integral_v<T>; // concept : reserved
template <typename T>
concept _ConceptUpper = std::is_integral_v<T>; // concept : reserved
template <typename T>
concept __conceptLead = std::is_integral_v<T>; // concept : reserved
template <typename T>
concept Concept__Middle = std::is_integral_v<T>; // concept : reserved
template <typename T>
concept ConceptTrail__ = std::is_integral_v<T>; // concept : reserved
template <typename T>
concept ConceptOk = std::is_integral_v<T>; // concept : ok

// namespace names
namespace _namespaceLower // namespace : reserved
{
} // namespace _namespaceLower

namespace _NamespaceUpper // namespace : reserved
{
} // namespace _NamespaceUpper

namespace __namespaceLead // namespace : reserved
{
} // namespace __namespaceLead

namespace Namespace__Middle // namespace : reserved
{
} // namespace Namespace__Middle

namespace NamespaceTrail__ // namespace : reserved
{
} // namespace NamespaceTrail__

namespace NamespaceOk // namespace : ok
{
} // namespace NamespaceOk

// namespace alias names
namespace _namespaceAliasLower = HeaderScope;   // namespace alias : reserved
namespace _NamespaceAliasUpper = HeaderScope;   // namespace alias : reserved
namespace __namespaceAliasLead = HeaderScope;   // namespace alias : reserved
namespace NamespaceAlias__Middle = HeaderScope; // namespace alias : reserved
namespace NamespaceAliasTrail__ = HeaderScope;  // namespace alias : reserved
namespace NamespaceAliasOk = HeaderScope;       // namespace alias : ok

// class template names
template <typename T>
class _classTemplateLower // class template : reserved
{
public:
    T Value{};
};

template <typename T>
class _ClassTemplateUpper // class template : reserved
{
public:
    T Value{};
};

template <typename T>
class __classTemplateLead // class template : reserved
{
public:
    T Value{};
};

template <typename T>
class ClassTemplate__Middle // class template : reserved
{
public:
    T Value{};
};

template <typename T>
class ClassTemplateTrail__ // class template : reserved
{
public:
    T Value{};
};

// class template parameters
template <typename _typeLower,   // class template parameter : ok
          typename _TypeUpper,   // class template parameter : reserved
          typename __typeLead,   // class template parameter : reserved
          typename type__Middle, // class template parameter : reserved
          typename typeTrail__,  // class template parameter : reserved
          typename TypeOk>       // class template parameter : ok
class ClassTemplateOk            // class template : ok
{
public:
    _typeLower Lower{};    // field : ok
    _TypeUpper Upper{};    // field : ok
    __typeLead Lead{};     // field : ok
    type__Middle Middle{}; // field : ok
    typeTrail__ Trail{};   // field : ok
    TypeOk Ok{};           // field : ok
};

template <typename _>     // class template parameter : ok
class PlaceholderTemplate // class template : ok
{
public:
    _ Value{}; // field : ok
};

// function template parameters
template <typename _argumentLower,   // function template parameter : ok
          typename _ArgumentUpper,   // function template parameter : reserved
          typename __argumentLead,   // function template parameter : reserved
          typename argument__Middle, // function template parameter : reserved
          typename argumentTrail__,  // function template parameter : reserved
          typename ArgumentOk>       // function template parameter : ok
std::size_t FunctionTemplate(const _argumentLower& lower,
                             const _ArgumentUpper& upper,
                             const __argumentLead& lead,
                             const argument__Middle& middle,
                             const argumentTrail__& trail,
                             const ArgumentOk& ok)
{
    return sizeof(lower) + sizeof(upper) + sizeof(lead) + sizeof(middle) + sizeof(trail) + sizeof(ok);
}

// non-type template parameters
template <int _valueLower,   // non-type template parameter : ok
          int _ValueUpper,   // non-type template parameter : reserved
          int __valueLead,   // non-type template parameter : reserved
          int value__Middle, // non-type template parameter : reserved
          int valueTrail__,  // non-type template parameter : reserved
          int ValueOk>       // non-type template parameter : ok
struct ValueTemplate
{
    static constexpr int SUM = _valueLower + _ValueUpper + __valueLead + value__Middle + valueTrail__ + ValueOk;
};

// template template parameters
template <typename T>
struct Box
{
    T Value{};
};

template <template <typename> typename _wrapperLower,   // template template parameter : ok
          template <typename> typename _WrapperUpper,   // template template parameter : reserved
          template <typename> typename __wrapperLead,   // template template parameter : reserved
          template <typename> typename wrapper__Middle, // template template parameter : reserved
          template <typename> typename wrapperTrail__,  // template template parameter : reserved
          template <typename> typename WrapperOk>       // template template parameter : ok
struct WrapperTemplate
{
    _wrapperLower<int> Lower{};
    _WrapperUpper<std::string> Upper{};
    __wrapperLead<double> Lead{};
    wrapper__Middle<bool> Middle{};
    wrapperTrail__<char> Trail{};
    WrapperOk<std::vector<int>> Ok{};
};

// parameter packs: template parameter pack and function parameter pack
template <typename... _packLower>                           // template parameter pack : ok
std::size_t PackLower(const _packLower&... _argumentsLower) // function parameter pack : ok
{
    return sizeof...(_argumentsLower);
}

template <typename... _PackUpper>                           // template parameter pack : reserved
std::size_t PackUpper(const _PackUpper&... _ArgumentsUpper) // function parameter pack : reserved
{
    return sizeof...(_ArgumentsUpper);
}

template <typename... __packLead>                          // template parameter pack : reserved
std::size_t PackLead(const __packLead&... __argumentsLead) // function parameter pack : reserved
{
    return sizeof...(__argumentsLead);
}

template <typename... pack__Middle>                              // template parameter pack : reserved
std::size_t PackMiddle(const pack__Middle&... arguments__Middle) // function parameter pack : reserved
{
    return sizeof...(arguments__Middle);
}

template <typename... packTrail__>                            // template parameter pack : reserved
std::size_t PackTrail(const packTrail__&... argumentsTrail__) // function parameter pack : reserved
{
    return sizeof...(argumentsTrail__);
}

template <typename... PackOk>                            // template parameter pack : ok
std::size_t PackOkFunction(const PackOk&... argumentsOk) // function parameter pack : ok
{
    return sizeof...(argumentsOk);
}

// variable templates
template <typename T>
const T _variableTemplateLower = T{}; // variable template : reserved
template <typename T>
const T _VariableTemplateUpper = T{}; // variable template : reserved
template <typename T>
const T __variableTemplateLead = T{}; // variable template : reserved
template <typename T>
const T variableTemplate__Middle = T{}; // variable template : reserved
template <typename T>
const T variableTemplateTrail__ = T{}; // variable template : reserved
template <typename T>
const T VARIABLE_TEMPLATE_OK = T{}; // variable template : ok

// alias templates
template <typename T>
using _aliasTemplateLower = std::vector<T>; // alias template : reserved
template <typename T>
using _AliasTemplateUpper = std::vector<T>; // alias template : reserved
template <typename T>
using __aliasTemplateLead = std::vector<T>; // alias template : reserved
template <typename T>
using AliasTemplate__Middle = std::vector<T>; // alias template : reserved
template <typename T>
using AliasTemplateTrail__ = std::vector<T>; // alias template : reserved
template <typename T>
using AliasTemplateOk = std::vector<T>; // alias template : ok

// user-defined literal suffixes. Without a space after "" the suffix is part of the literal token,
// not an identifier, so [lex.name] does not apply; [usrlit.suffix] instead reserves suffixes that
// do not start with '_' and suffixes that contain '__'. With a space the suffix is an identifier
// ([over.literal], deprecated in C++23) and [lex.name] applies as well.
std::string operator""_suffixLower(const char* text, std::size_t length) // ud-suffix : ok
{
    return std::string(text, length);
}

std::string operator""_SuffixUpper(const char* text, std::size_t length) // ud-suffix : ok (not an identifier)
{
    return std::string(text, length);
}

std::string operator""__suffixLead(const char* text, std::size_t length) // ud-suffix : reserved ([usrlit.suffix])
{
    return std::string(text, length);
}

std::string operator""_suffix__Middle(const char* text, std::size_t length) // ud-suffix : reserved ([usrlit.suffix])
{
    return std::string(text, length);
}

std::string operator""_suffixTrail__(const char* text, std::size_t length) // ud-suffix : reserved ([usrlit.suffix])
{
    return std::string(text, length);
}

std::string operator"" suffixNoUnderscore(const char* text, std::size_t length) // literal operator identifier : reserved ([usrlit.suffix]; clang-format adds the space)
{
    return std::string(text, length);
}

std::string operator"" _spacedLower(const char* text, std::size_t length) // literal operator identifier : ok (deprecated form)
{
    return std::string(text, length);
}

std::string operator"" _SpacedUpper(const char* text, std::size_t length) // literal operator identifier : reserved
{
    return std::string(text, length);
}

std::string operator"" __spacedLead(const char* text, std::size_t length) // literal operator identifier : reserved
{
    return std::string(text, length);
}

// =============================================================================================
// Definitions of pedantic.hpp declarations: in the main file, so reported here
// =============================================================================================

int _externLower = 0;   // extern variable definition : reserved
int _ExternUpper = 0;   // extern variable definition : reserved
int __externLead = 0;   // extern variable definition : reserved
int extern__Middle = 0; // extern variable definition : reserved
int externTrail__ = 0;  // extern variable definition : reserved
int externOk = 0;       // extern variable definition : ok

extern "C"
{
    int _cFunctionLower(int value) // extern "C" function definition : reserved
    {
        return value;
    }

    int _CFunctionUpper(int value) // extern "C" function definition : reserved
    {
        return value;
    }

    int __cFunctionLead(int value) // extern "C" function definition : reserved
    {
        return value;
    }

    int cFunction__Middle(int value) // extern "C" function definition : reserved
    {
        return value;
    }

    int cFunctionTrail__(int value) // extern "C" function definition : reserved
    {
        return value;
    }

    int cFunctionOk(int value) // extern "C" function definition : ok
    {
        return value;
    }

    int _cVariableLower = 0;   // extern "C" variable definition : reserved
    int _CVariableUpper = 0;   // extern "C" variable definition : reserved
    int __cVariableLead = 0;   // extern "C" variable definition : reserved
    int cVariable__Middle = 0; // extern "C" variable definition : reserved
    int cVariableTrail__ = 0;  // extern "C" variable definition : reserved
    int cVariableOk = 0;       // extern "C" variable definition : ok
}

std::size_t _headerFunctionLower(const std::string& text) // function definition : reserved
{
    return text.size();
}

std::size_t _HeaderFunctionUpper(const std::string& text) // function definition : reserved
{
    return text.size();
}

std::size_t __headerFunctionLead(const std::string& text) // function definition : reserved
{
    return text.size();
}

std::size_t headerFunction__Middle(const std::string& text) // function definition : reserved
{
    return text.size();
}

std::size_t headerFunctionTrail__(const std::string& text) // function definition : reserved
{
    return text.size();
}

std::size_t HeaderFunctionOk(const std::string& text) // function definition : ok
{
    return text.size();
}

int HeaderParameters(int _headerParameterLower,   // parameter : ok
                     int _HeaderParameterUpper,   // parameter : reserved
                     int __headerParameterLead,   // parameter : reserved
                     int headerParameter__Middle, // parameter : reserved
                     int headerParameterTrail__,  // parameter : reserved
                     int headerParameterOk,       // parameter : ok
                     int _)                       // parameter : ok
{
    return _headerParameterLower + _HeaderParameterUpper + __headerParameterLead + headerParameter__Middle + headerParameterTrail__ + headerParameterOk + _;
}

int HeaderClassOk::_headerMethodLower() const // method definition : ok
{
    return _headerFieldLower;
}

int HeaderClassOk::_HeaderMethodUpper() const // method definition : reserved
{
    return 1;
}

int HeaderClassOk::__headerMethodLead() const // method definition : reserved
{
    return 1;
}

int HeaderClassOk::headerMethod__Middle() const // method definition : reserved
{
    return 1;
}

int HeaderClassOk::headerMethodTrail__() const // method definition : reserved
{
    return 1;
}

int HeaderClassOk::HeaderMethodOk() const // method definition : ok
{
    return HeaderFieldOk;
}

int HeaderClassOk::_headerStaticLower = 0;   // static data member definition : ok
int HeaderClassOk::_HeaderStaticUpper = 0;   // static data member definition : reserved
int HeaderClassOk::__headerStaticLead = 0;   // static data member definition : reserved
int HeaderClassOk::headerStatic__Middle = 0; // static data member definition : reserved
int HeaderClassOk::headerStaticTrail__ = 0;  // static data member definition : reserved
int HeaderClassOk::HeaderStaticOk = 0;       // static data member definition : ok

int HeaderScope::_headerScopeFunctionLower() // namespace function definition : ok
{
    return HeaderScope::_headerScopeLower;
}

// =============================================================================================
// Anonymous namespace: not the global namespace, so _lower and _ are ok
// =============================================================================================

namespace
{
// variables
int _anonymousLower = 0;   // anonymous namespace variable : ok
int _AnonymousUpper = 0;   // anonymous namespace variable : reserved
int __anonymousLead = 0;   // anonymous namespace variable : reserved
int anonymous__Middle = 0; // anonymous namespace variable : reserved
int anonymousTrail__ = 0;  // anonymous namespace variable : reserved
int anonymousOk = 0;       // anonymous namespace variable : ok
int _ = 0;                 // anonymous namespace variable : ok

// functions
int _anonymousFunctionLower() // anonymous namespace function : ok
{
    return 1;
}

int _AnonymousFunctionUpper() // anonymous namespace function : reserved
{
    return 1;
}

int __anonymousFunctionLead() // anonymous namespace function : reserved
{
    return 1;
}

int anonymousFunction__Middle() // anonymous namespace function : reserved
{
    return 1;
}

int anonymousFunctionTrail__() // anonymous namespace function : reserved
{
    return 1;
}

int AnonymousFunctionOk() // anonymous namespace function : ok
{
    return 1;
}

// class names
class _anonymousClassLower // anonymous namespace class : ok
{
};

class _AnonymousClassUpper // anonymous namespace class : reserved
{
};

class __anonymousClassLead // anonymous namespace class : reserved
{
};

class AnonymousClass__Middle // anonymous namespace class : reserved
{
};

class AnonymousClassTrail__ // anonymous namespace class : reserved
{
};

class AnonymousClassOk // anonymous namespace class : ok
{
};

// plain enum enumerators land in the anonymous namespace
enum AnonymousEnum // anonymous namespace enum : ok
{
    _anonymousEnumeratorLower,   // anonymous namespace enumerator : ok
    _AnonymousEnumeratorUpper,   // anonymous namespace enumerator : reserved
    __anonymousEnumeratorLead,   // anonymous namespace enumerator : reserved
    anonymousEnumerator__Middle, // anonymous namespace enumerator : reserved
    anonymousEnumeratorTrail__,  // anonymous namespace enumerator : reserved
    AnonymousEnumeratorOk        // anonymous namespace enumerator : ok
};
} // namespace

// =============================================================================================
// Named namespace: _lower and _ are ok
// =============================================================================================

namespace NamedScope // namespace : ok
{
// variables
int _namedLower = 0;   // namespace variable : ok
int _NamedUpper = 0;   // namespace variable : reserved
int __namedLead = 0;   // namespace variable : reserved
int named__Middle = 0; // namespace variable : reserved
int namedTrail__ = 0;  // namespace variable : reserved
int namedOk = 0;       // namespace variable : ok
int _ = 0;             // namespace variable : ok

// extern "C" inside a named namespace: [lex.name] looks at the namespace, but the C symbol is
// shared with every other C-linkage declaration of that name ([dcl.link])
extern "C" int _namedCFunctionLower(int value) // extern "C" function in a namespace : ok
{
    return value;
}

extern "C" int _NamedCFunctionUpper(int value) // extern "C" function in a namespace : reserved
{
    return value;
}

// functions
int _namedFunctionLower() // namespace function : ok
{
    return 1;
}

int _NamedFunctionUpper() // namespace function : reserved
{
    return 1;
}

int __namedFunctionLead() // namespace function : reserved
{
    return 1;
}

int namedFunction__Middle() // namespace function : reserved
{
    return 1;
}

int namedFunctionTrail__() // namespace function : reserved
{
    return 1;
}

int NamedFunctionOk() // namespace function : ok
{
    return 1;
}

// class names
class _namedClassLower // namespace class : ok
{
};

class _NamedClassUpper // namespace class : reserved
{
};

class __namedClassLead // namespace class : reserved
{
};

class NamedClass__Middle // namespace class : reserved
{
};

class NamedClassTrail__ // namespace class : reserved
{
};

class NamedClassOk // namespace class : ok
{
};

// plain enum enumerators land in the named namespace
enum NamedEnum // namespace enum : ok
{
    _namedEnumeratorLower,   // namespace enumerator : ok
    _NamedEnumeratorUpper,   // namespace enumerator : reserved
    __namedEnumeratorLead,   // namespace enumerator : reserved
    namedEnumerator__Middle, // namespace enumerator : reserved
    namedEnumeratorTrail__,  // namespace enumerator : reserved
    NamedEnumeratorOk        // namespace enumerator : ok
};

// nested namespace names
namespace _nestedLower // nested namespace : ok
{
} // namespace _nestedLower

namespace _NestedUpper // nested namespace : reserved
{
} // namespace _NestedUpper

namespace __nestedLead // nested namespace : reserved
{
} // namespace __nestedLead

namespace Nested__Middle // nested namespace : reserved
{
} // namespace Nested__Middle

namespace NestedTrail__ // nested namespace : reserved
{
} // namespace NestedTrail__

namespace NestedOk // nested namespace : ok
{
} // namespace NestedOk
} // namespace NamedScope

// =============================================================================================
// Class scope: _lower and _ are ok
// =============================================================================================

class ClassScope // class : ok
{
public:
    // nested classes
    class _nestedClassLower // nested class : ok
    {
    };

    class _NestedClassUpper // nested class : reserved
    {
    };

    class __nestedClassLead // nested class : reserved
    {
    };

    class NestedClass__Middle // nested class : reserved
    {
    };

    class NestedClassTrail__ // nested class : reserved
    {
    };

    class NestedClassOk // nested class : ok
    {
    };

    // member type aliases
    using _memberAliasLower = std::string;   // member type alias : ok
    using _MemberAliasUpper = std::string;   // member type alias : reserved
    using __memberAliasLead = std::string;   // member type alias : reserved
    using MemberAlias__Middle = std::string; // member type alias : reserved
    using MemberAliasTrail__ = std::string;  // member type alias : reserved
    using MemberAliasOk = std::string;       // member type alias : ok

    // plain enum enumerators land in the class scope
    enum MemberEnum // member enum : ok
    {
        _memberEnumeratorLower,   // member enumerator : ok
        _MemberEnumeratorUpper,   // member enumerator : reserved
        __memberEnumeratorLead,   // member enumerator : reserved
        memberEnumerator__Middle, // member enumerator : reserved
        memberEnumeratorTrail__,  // member enumerator : reserved
        MemberEnumeratorOk        // member enumerator : ok
    };

    // methods
    [[nodiscard]] int _methodLower() const // method : ok
    {
        return _fieldLower;
    }

    [[nodiscard]] int _MethodUpper() const // method : reserved
    {
        return 1;
    }

    [[nodiscard]] int __methodLead() const // method : reserved
    {
        return 1;
    }

    [[nodiscard]] int method__Middle() const // method : reserved
    {
        return 1;
    }

    [[nodiscard]] int methodTrail__() const // method : reserved
    {
        return 1;
    }

    [[nodiscard]] int MethodOk() const // method : ok
    {
        return FieldOk;
    }

    // static methods
    static int _staticMethodLower() // static method : ok
    {
        return 1;
    }

    static int _StaticMethodUpper() // static method : reserved
    {
        return 1;
    }

    static int __staticMethodLead() // static method : reserved
    {
        return 1;
    }

    static int staticMethod__Middle() // static method : reserved
    {
        return 1;
    }

    static int staticMethodTrail__() // static method : reserved
    {
        return 1;
    }

    static int StaticMethodOk() // static method : ok
    {
        return 1;
    }

    // member function template parameters
    template <typename _memberTypeLower,   // member template parameter : ok
              typename _MemberTypeUpper,   // member template parameter : reserved
              typename __memberTypeLead,   // member template parameter : reserved
              typename memberType__Middle, // member template parameter : reserved
              typename memberTypeTrail__,  // member template parameter : reserved
              typename MemberTypeOk>       // member template parameter : ok
    [[nodiscard]] std::size_t MemberTemplate() const
    {
        return sizeof(_memberTypeLower) + sizeof(_MemberTypeUpper) + sizeof(__memberTypeLead) + sizeof(memberType__Middle) + sizeof(memberTypeTrail__) + sizeof(MemberTypeOk);
    }

    // static data members
    inline static int _staticFieldLower = 0;   // static data member : ok
    inline static int _StaticFieldUpper = 0;   // static data member : reserved
    inline static int __staticFieldLead = 0;   // static data member : reserved
    inline static int staticField__Middle = 0; // static data member : reserved
    inline static int staticFieldTrail__ = 0;  // static data member : reserved
    inline static int StaticFieldOk = 0;       // static data member : ok

    // static constexpr data members
    static constexpr int _memberConstantLower = 1;    // class constant : ok
    static constexpr int _MEMBER_CONSTANT_UPPER = 1;  // class constant : reserved
    static constexpr int __MEMBER_CONSTANT_LEAD = 1;  // class constant : reserved
    static constexpr int MEMBER__CONSTANT_MIDDLE = 1; // class constant : reserved
    static constexpr int MEMBER_CONSTANT_TRAIL__ = 1; // class constant : reserved
    static constexpr int MEMBER_CONSTANT_OK = 1;      // class constant : ok

    // fields
    int _fieldLower{};              // field : ok
    std::string _FieldUpper{};      // field : reserved
    std::vector<int> __fieldLead{}; // field : reserved
    double field__Middle{};         // field : reserved
    bool fieldTrail__{};            // field : reserved
    int FieldOk{};                  // field : ok
    int _{};                        // field : ok

    // bit-fields
    unsigned int _bitLower : 1 {};   // bit-field : ok
    unsigned int _BitUpper : 1 {};   // bit-field : reserved
    unsigned int __bitLead : 1 {};   // bit-field : reserved
    unsigned int bit__Middle : 1 {}; // bit-field : reserved
    unsigned int bitTrail__ : 1 {};  // bit-field : reserved
    unsigned int BitOk : 1 {};       // bit-field : ok
};

// =============================================================================================
// Block scope: _lower and _ are ok
// =============================================================================================

int BlockScope(int _parameterLower,   // parameter : ok
               int _ParameterUpper,   // parameter : reserved
               int __parameterLead,   // parameter : reserved
               int parameter__Middle, // parameter : reserved
               int parameterTrail__,  // parameter : reserved
               int parameterOk)       // parameter : ok
{
    // local variables
    int _localLower = _parameterLower;     // local variable : ok
    int _LocalUpper = _ParameterUpper;     // local variable : reserved
    int __localLead = __parameterLead;     // local variable : reserved
    int local__Middle = parameter__Middle; // local variable : reserved
    int localTrail__ = parameterTrail__;   // local variable : reserved
    int localOk = parameterOk;             // local variable : ok
    int _ = 0;                             // local variable : ok

    // const and constexpr locals
    const std::string _constLocalLower{};     // const local : ok
    const std::string _ConstLocalUpper{};     // const local : reserved
    constexpr int __constexprLocalLead = 1;   // constexpr local : reserved
    constexpr int constexprLocal__Middle = 1; // constexpr local : reserved
    constexpr int constexprLocalTrail__ = 1;  // constexpr local : reserved
    constexpr int constexprLocalOk = 1;       // constexpr local : ok

    // static locals
    static int _staticLocalLower = 0;   // static local : ok
    static int _StaticLocalUpper = 0;   // static local : reserved
    static int __staticLocalLead = 0;   // static local : reserved
    static int staticLocal__Middle = 0; // static local : reserved
    static int staticLocalTrail__ = 0;  // static local : reserved
    static int staticLocalOk = 0;       // static local : ok

    // thread_local locals
    thread_local int _threadLocalLower = 0;   // thread_local local : ok
    thread_local int _ThreadLocalUpper = 0;   // thread_local local : reserved
    thread_local int __threadLocalLead = 0;   // thread_local local : reserved
    thread_local int threadLocal__Middle = 0; // thread_local local : reserved
    thread_local int threadLocalTrail__ = 0;  // thread_local local : reserved
    thread_local int threadLocalOk = 0;       // thread_local local : ok

    // local classes
    struct _localStructLower // local struct : ok
    {
        int Value{};
    };

    struct _LocalStructUpper // local struct : reserved
    {
        int Value{};
    };

    struct __localStructLead // local struct : reserved
    {
        int Value{};
    };

    struct LocalStruct__Middle // local struct : reserved
    {
        int Value{};
    };

    struct LocalStructTrail__ // local struct : reserved
    {
        int Value{};
    };

    struct LocalStructOk // local struct : ok
    {
        int Value{};
    };

    // local type aliases
    using _localAliasLower = std::vector<int>;   // local type alias : ok
    using _LocalAliasUpper = std::vector<int>;   // local type alias : reserved
    using __localAliasLead = std::vector<int>;   // local type alias : reserved
    using LocalAlias__Middle = std::vector<int>; // local type alias : reserved
    using LocalAliasTrail__ = std::vector<int>;  // local type alias : reserved
    using LocalAliasOk = std::vector<int>;       // local type alias : ok

    // plain enum enumerators land in the block
    enum LocalEnum // local enum : ok
    {
        _localEnumeratorLower,   // local enumerator : ok
        _LocalEnumeratorUpper,   // local enumerator : reserved
        __localEnumeratorLead,   // local enumerator : reserved
        localEnumerator__Middle, // local enumerator : reserved
        localEnumeratorTrail__,  // local enumerator : reserved
        LocalEnumeratorOk        // local enumerator : ok
    };

    int total = _localLower + _LocalUpper + __localLead + local__Middle + localTrail__ + localOk + _;
    total += static_cast<int>(_constLocalLower.size() + _ConstLocalUpper.size());
    total += __constexprLocalLead + constexprLocal__Middle + constexprLocalTrail__ + constexprLocalOk;
    total += _staticLocalLower + _StaticLocalUpper + __staticLocalLead + staticLocal__Middle + staticLocalTrail__ + staticLocalOk;
    total += _threadLocalLower + _ThreadLocalUpper + __threadLocalLead + threadLocal__Middle + threadLocalTrail__ + threadLocalOk;
    total += _localStructLower{}.Value + _LocalStructUpper{}.Value + __localStructLead{}.Value + LocalStruct__Middle{}.Value + LocalStructTrail__{}.Value + LocalStructOk{}.Value;
    total += static_cast<int>(_localAliasLower{}.size() + _LocalAliasUpper{}.size() + __localAliasLead{}.size() + LocalAlias__Middle{}.size() + LocalAliasTrail__{}.size() + LocalAliasOk{}.size());
    total += _localEnumeratorLower + _LocalEnumeratorUpper + __localEnumeratorLead + localEnumerator__Middle + localEnumeratorTrail__ + LocalEnumeratorOk;

    // lambda init-captures and parameters
    const auto lambda = [_captureLower = 1,     // init-capture : ok
                         _CaptureUpper = 2,     // init-capture : reserved
                         __captureLead = 3,     // init-capture : reserved
                         capture__Middle = 4,   // init-capture : reserved
                         captureTrail__ = 5,    // init-capture : reserved
                         captureOk = 6](        // init-capture : ok
                            int _lambdaLower,   // lambda parameter : ok
                            int _LambdaUpper,   // lambda parameter : reserved
                            int __lambdaLead,   // lambda parameter : reserved
                            int lambda__Middle, // lambda parameter : reserved
                            int lambdaTrail__,  // lambda parameter : reserved
                            int lambdaOk,       // lambda parameter : ok
                            int _) {            // lambda parameter : ok
        return _captureLower + _CaptureUpper + __captureLead + capture__Middle + captureTrail__ + captureOk + _lambdaLower + _LambdaUpper + __lambdaLead + lambda__Middle + lambdaTrail__ + lambdaOk + _;
    };
    total += lambda(1, 2, 3, 4, 5, 6, 7);

    // structured bindings
    {
        const auto [_localBindingLower,   // local structured binding : ok
                    _LocalBindingUpper,   // local structured binding : reserved
                    __localBindingLead,   // local structured binding : reserved
                    localBinding__Middle, // local structured binding : reserved
                    localBindingTrail__,  // local structured binding : reserved
                    localBindingOk] =     // local structured binding : ok
            std::array<int, 6>{ 1, 2, 3, 4, 5, 6 };
        total += _localBindingLower + _LocalBindingUpper + __localBindingLead + localBinding__Middle + localBindingTrail__ + localBindingOk;
    }
    {
        const auto [_, second] = std::pair<int, std::string>{ 1, "second" }; // local structured binding : ok
        total += _ + static_cast<int>(second.size());
    }

    // range-for variables
    const std::vector<int> values{ 1, 2, 3 };
    for (const int _itemLower : values) // range-for variable : ok
    {
        total += _itemLower;
    }
    for (const int _ItemUpper : values) // range-for variable : reserved
    {
        total += _ItemUpper;
    }
    for (const int __itemLead : values) // range-for variable : reserved
    {
        total += __itemLead;
    }
    for (const int item__Middle : values) // range-for variable : reserved
    {
        total += item__Middle;
    }
    for (const int itemTrail__ : values) // range-for variable : reserved
    {
        total += itemTrail__;
    }
    for (const int itemOk : values) // range-for variable : ok
    {
        total += itemOk;
    }
    for (const int _ : values) // range-for variable : ok
    {
        total += _;
    }

    // catch parameters
    try
    {
        throw std::runtime_error("lower");
    }
    catch (const std::runtime_error& _errorLower) // catch parameter : ok
    {
        total += static_cast<int>(std::string(_errorLower.what()).size());
    }
    try
    {
        throw std::runtime_error("upper");
    }
    catch (const std::runtime_error& _ErrorUpper) // catch parameter : reserved
    {
        total += static_cast<int>(std::string(_ErrorUpper.what()).size());
    }
    try
    {
        throw std::runtime_error("lead");
    }
    catch (const std::runtime_error& __errorLead) // catch parameter : reserved
    {
        total += static_cast<int>(std::string(__errorLead.what()).size());
    }
    try
    {
        throw std::runtime_error("middle");
    }
    catch (const std::runtime_error& error__Middle) // catch parameter : reserved
    {
        total += static_cast<int>(std::string(error__Middle.what()).size());
    }
    try
    {
        throw std::runtime_error("trail");
    }
    catch (const std::runtime_error& errorTrail__) // catch parameter : reserved
    {
        total += static_cast<int>(std::string(errorTrail__.what()).size());
    }
    try
    {
        throw std::runtime_error("ok");
    }
    catch (const std::runtime_error& errorOk) // catch parameter : ok
    {
        total += static_cast<int>(std::string(errorOk.what()).size());
    }
    try
    {
        throw std::runtime_error("placeholder");
    }
    catch (const std::runtime_error& _) // catch parameter : ok
    {
        total += static_cast<int>(std::string(_.what()).size());
    }

    // labels: function scope, never the global namespace
    goto _labelLower;
_labelLower: // label : ok
    goto _LabelUpper;
_LabelUpper: // label : reserved
    goto __labelLead;
__labelLead: // label : reserved
    goto label__Middle;
label__Middle: // label : reserved
    goto labelTrail__;
labelTrail__: // label : reserved
    goto labelOk;
labelOk: // label : ok
    goto _;
_: // label : ok
    return total;
}

// =============================================================================================
// Uses: instantiate every template with two types and call every function, so that each case
// also appears in template instantiations and must still be reported once, from its definition
// =============================================================================================

int main()
{
    int total = _macroLower + _MACRO_UPPER + __MACRO_LEAD + MACRO__MIDDLE + MACRO_TRAIL__ + MACRO_OK;

    // global namespace
    total += _globalLower + static_cast<int>(_GlobalUpper.size() + __globalLead.size()) + static_cast<int>(global__Middle) + (globalTrail__ ? 1 : 0) + globalOk + ::_;
    total += _GLOBAL_CONSTANT_UPPER + _globalConstantLower + __GLOBAL_CONSTANT_LEAD + GLOBAL__CONSTANT_MIDDLE + GLOBAL_CONSTANT_TRAIL__ + GLOBAL_CONSTANT_OK;
    total += _constexprLower + _ConstexprUpper + __constexprLead + constexpr__Middle + constexprTrail__ + CONSTEXPR_OK;
    total += _staticLower + _StaticUpper + __staticLead + static__Middle + staticTrail__ + staticOk;
    total += _threadLower + _ThreadUpper + __threadLead + thread__Middle + threadTrail__ + threadOk;
    total += _bindingLower + static_cast<int>(_BindingUpper.size()) + static_cast<int>(__bindingLead) + (binding__Middle ? 1 : 0) + bindingTrail__ + bindingOk;
    total += _functionLower() + _FunctionUpper() + __functionLead() + function__Middle() + functionTrail__() + FunctionOk();
    total += _structLower{}.Value + _StructUpper{}.Value + __structLead{}.Value + Struct__Middle{}.Value + StructTrail__{}.Value + StructOk{}.Value;
    total += static_cast<int>(EnumLowerValue) + static_cast<int>(EnumUpperValue) + static_cast<int>(EnumLeadValue) + static_cast<int>(EnumMiddleValue) + static_cast<int>(EnumTrailValue);
    total += _enumeratorLower + _EnumeratorUpper + __enumeratorLead + enumerator__Middle + enumeratorTrail__ + EnumeratorOk;
    total += static_cast<int>(ScopedEnumOk::_scopedEnumeratorLower) + static_cast<int>(ScopedEnumOk::_);
    total += _typedefLower{} + _TypedefUpper{} + __typedefLead{} + Typedef__Middle{} + TypedefTrail__{} + TypedefOk{};
    total += static_cast<int>(_aliasLower{}.size() + _AliasUpper{}.size() + __aliasLead{}.size() + Alias__Middle{}.size() + AliasTrail__{}.size() + AliasOk{}.size());
    total += (_conceptLower<int> && _ConceptUpper<long> && __conceptLead<short> && Concept__Middle<char> && ConceptTrail__<unsigned int> && ConceptOk<bool>) ? 1 : 0;
    total += _namespaceAliasLower::_headerScopeLower + _NamespaceAliasUpper::_HeaderScopeUpper + __namespaceAliasLead::__headerScopeLead + NamespaceAlias__Middle::headerScope__Middle + NamespaceAliasTrail__::headerScopeTrail__ + NamespaceAliasOk::HeaderScopeOk;

    // class templates, each with two types
    total += _classTemplateLower<int>{}.Value + static_cast<int>(_classTemplateLower<std::string>{}.Value.size());
    total += _ClassTemplateUpper<int>{}.Value + static_cast<int>(_ClassTemplateUpper<std::string>{}.Value.size());
    total += __classTemplateLead<int>{}.Value + static_cast<int>(__classTemplateLead<std::string>{}.Value.size());
    total += ClassTemplate__Middle<int>{}.Value + static_cast<int>(ClassTemplate__Middle<std::string>{}.Value.size());
    total += ClassTemplateTrail__<int>{}.Value + static_cast<int>(ClassTemplateTrail__<std::string>{}.Value.size());
    total += ClassTemplateOk<int, int, int, int, int, int>{}.Ok + static_cast<int>(ClassTemplateOk<std::string, std::string, std::string, std::string, std::string, std::string>{}.Ok.size());
    total += PlaceholderTemplate<int>{}.Value + static_cast<int>(PlaceholderTemplate<std::string>{}.Value.size());
    total += HeaderTemplate<int, int, int, int, int, int>{}.Ok + static_cast<int>(HeaderTemplate<std::string, std::string, std::string, std::string, std::string, std::string>{}.Ok.size());
    total += ValueTemplate<1, 2, 3, 4, 5, 6>::SUM + ValueTemplate<6, 5, 4, 3, 2, 1>::SUM;
    total += WrapperTemplate<Box, Box, Box, Box, Box, Box>{}.Lower.Value;
    total += WrapperTemplate<std::vector, std::vector, std::vector, std::vector, std::vector, std::vector>{}.Lower.empty() ? 1 : 0;

    // function templates, each with two sets of types
    total += static_cast<int>(FunctionTemplate(1, 2, 3, 4, 5, 6) + FunctionTemplate(std::string{}, 2.0, 'c', true, 5L, std::vector<int>{}));
    total += static_cast<int>(PackLower(1, 2) + PackLower(std::string{}));
    total += static_cast<int>(PackUpper(1, 2) + PackUpper(std::string{}));
    total += static_cast<int>(PackLead(1, 2) + PackLead(std::string{}));
    total += static_cast<int>(PackMiddle(1, 2) + PackMiddle(std::string{}));
    total += static_cast<int>(PackTrail(1, 2) + PackTrail(std::string{}));
    total += static_cast<int>(PackOkFunction(1, 2) + PackOkFunction(std::string{}));

    // variable and alias templates, each with two types
    total += _variableTemplateLower<int> + static_cast<int>(_variableTemplateLower<std::string>.size());
    total += _VariableTemplateUpper<int> + static_cast<int>(_VariableTemplateUpper<std::string>.size());
    total += __variableTemplateLead<int> + static_cast<int>(__variableTemplateLead<std::string>.size());
    total += variableTemplate__Middle<int> + static_cast<int>(variableTemplate__Middle<std::string>.size());
    total += variableTemplateTrail__<int> + static_cast<int>(variableTemplateTrail__<std::string>.size());
    total += VARIABLE_TEMPLATE_OK<int> + static_cast<int>(VARIABLE_TEMPLATE_OK<std::string>.size());
    total += static_cast<int>(_aliasTemplateLower<int>{}.size() + _aliasTemplateLower<std::string>{}.size());
    total += static_cast<int>(_AliasTemplateUpper<int>{}.size() + _AliasTemplateUpper<std::string>{}.size());
    total += static_cast<int>(__aliasTemplateLead<int>{}.size() + __aliasTemplateLead<std::string>{}.size());
    total += static_cast<int>(AliasTemplate__Middle<int>{}.size() + AliasTemplate__Middle<std::string>{}.size());
    total += static_cast<int>(AliasTemplateTrail__<int>{}.size() + AliasTemplateTrail__<std::string>{}.size());
    total += static_cast<int>(AliasTemplateOk<int>{}.size() + AliasTemplateOk<std::string>{}.size());

    // user-defined literals
    total += static_cast<int>("a"_suffixLower.size() + "b"_SuffixUpper.size() + "c"__suffixLead.size() + "d"_suffix__Middle.size() + "e"_suffixTrail__.size());
    total += static_cast<int>("f"_spacedLower.size() + "g"_SpacedUpper.size() + "h"__spacedLead.size());

    // header declarations
    total += _externLower + _ExternUpper + __externLead + extern__Middle + externTrail__ + externOk;
    total += _cFunctionLower(1) + _CFunctionUpper(1) + __cFunctionLead(1) + cFunction__Middle(1) + cFunctionTrail__(1) + cFunctionOk(1);
    total += _cVariableLower + _CVariableUpper + __cVariableLead + cVariable__Middle + cVariableTrail__ + cVariableOk;
    total += static_cast<int>(_inlineLower.size() + _InlineUpper.size() + __inlineLead.size() + inline__Middle.size() + inlineTrail__.size() + inlineOk.size());
    total += static_cast<int>(_headerFunctionLower("a") + _HeaderFunctionUpper("b") + __headerFunctionLead("c") + headerFunction__Middle("d") + headerFunctionTrail__("e") + HeaderFunctionOk("f"));
    total += HeaderParameters(1, 2, 3, 4, 5, 6, 7);
    const HeaderClassOk headerClass{};
    total += headerClass._headerMethodLower() + headerClass._HeaderMethodUpper() + headerClass.__headerMethodLead() + headerClass.headerMethod__Middle() + headerClass.headerMethodTrail__() + headerClass.HeaderMethodOk();
    total += HeaderClassOk::_headerStaticLower + HeaderClassOk::_HeaderStaticUpper + HeaderClassOk::__headerStaticLead + HeaderClassOk::headerStatic__Middle + HeaderClassOk::headerStaticTrail__ + HeaderClassOk::HeaderStaticOk;
    total += HeaderScope::_headerScopeFunctionLower() + HeaderScope::_;

    // anonymous namespace
    total += _anonymousLower + _AnonymousUpper + __anonymousLead + anonymous__Middle + anonymousTrail__ + anonymousOk;
    total += _anonymousFunctionLower() + _AnonymousFunctionUpper() + __anonymousFunctionLead() + anonymousFunction__Middle() + anonymousFunctionTrail__() + AnonymousFunctionOk();
    total += _anonymousEnumeratorLower + _AnonymousEnumeratorUpper + __anonymousEnumeratorLead + anonymousEnumerator__Middle + anonymousEnumeratorTrail__ + AnonymousEnumeratorOk;

    // named namespace
    total += NamedScope::_namedLower + NamedScope::_NamedUpper + NamedScope::__namedLead + NamedScope::named__Middle + NamedScope::namedTrail__ + NamedScope::namedOk + NamedScope::_;
    total += NamedScope::_namedCFunctionLower(1) + NamedScope::_NamedCFunctionUpper(1);
    total += NamedScope::_namedFunctionLower() + NamedScope::_NamedFunctionUpper() + NamedScope::__namedFunctionLead() + NamedScope::namedFunction__Middle() + NamedScope::namedFunctionTrail__() + NamedScope::NamedFunctionOk();
    total += NamedScope::_namedEnumeratorLower + NamedScope::NamedEnumeratorOk;

    // class scope
    const ClassScope classScope{};
    total += classScope._methodLower() + classScope._MethodUpper() + classScope.__methodLead() + classScope.method__Middle() + classScope.methodTrail__() + classScope.MethodOk();
    total += ClassScope::_staticMethodLower() + ClassScope::_StaticMethodUpper() + ClassScope::__staticMethodLead() + ClassScope::staticMethod__Middle() + ClassScope::staticMethodTrail__() + ClassScope::StaticMethodOk();
    total += static_cast<int>(classScope.MemberTemplate<int, int, int, int, int, int>() + classScope.MemberTemplate<std::string, double, char, bool, long, std::vector<int>>());
    total += ClassScope::_staticFieldLower + ClassScope::_StaticFieldUpper + ClassScope::__staticFieldLead + ClassScope::staticField__Middle + ClassScope::staticFieldTrail__ + ClassScope::StaticFieldOk;
    total += ClassScope::_memberConstantLower + ClassScope::_MEMBER_CONSTANT_UPPER + ClassScope::__MEMBER_CONSTANT_LEAD + ClassScope::MEMBER__CONSTANT_MIDDLE + ClassScope::MEMBER_CONSTANT_TRAIL__ + ClassScope::MEMBER_CONSTANT_OK;
    total += ClassScope::_memberEnumeratorLower + ClassScope::MemberEnumeratorOk + classScope._;

    // block scope
    total += BlockScope(1, 2, 3, 4, 5, 6);

    return total > 0 ? 0 : 1;
}
