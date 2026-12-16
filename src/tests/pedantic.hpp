// Copyright (c) 2026 Michael Filion
// This code is licensed under the MIT License (MIT).
// SPDX-License-Identifier: MIT

#pragma once

#include <cstddef>
#include <string>
#include <vector>

// Reserved identifier cases declared in a header and completed in pedantic.cpp.
//
// Expected results follow [lex.name] in the C++ standard:
// - an identifier that contains '__' anywhere, or that begins with '_' followed by an uppercase
//   letter, is reserved in every scope;
// - an identifier that begins with '_' (the bare '_' included) is reserved in the global namespace
//   only.
//
// Each kind is exercised with six shapes: _lower, _Upper, __lead, middle__, trail__ and a name
// that is ok everywhere.
//
// The cppward checks skip declarations outside the main file, so nothing declared here is reported
// when clang-tidy runs on pedantic.cpp; run it on this header to see them. The definitions that
// pedantic.cpp gives for declarations made here are in the main file and are reported there.

// =============================================================================================
// Global namespace
// =============================================================================================

// extern variables, defined in pedantic.cpp
extern int _externLower;   // extern variable : reserved
extern int _ExternUpper;   // extern variable : reserved
extern int __externLead;   // extern variable : reserved
extern int extern__Middle; // extern variable : reserved
extern int externTrail__;  // extern variable : reserved
extern int externOk;       // extern variable : ok

// extern "C" functions and variables, defined in pedantic.cpp
extern "C"
{
    int _cFunctionLower(int value);   // extern "C" function : reserved
    int _CFunctionUpper(int value);   // extern "C" function : reserved
    int __cFunctionLead(int value);   // extern "C" function : reserved
    int cFunction__Middle(int value); // extern "C" function : reserved
    int cFunctionTrail__(int value);  // extern "C" function : reserved
    int cFunctionOk(int value);       // extern "C" function : ok

    extern int _cVariableLower;   // extern "C" variable : reserved
    extern int _CVariableUpper;   // extern "C" variable : reserved
    extern int __cVariableLead;   // extern "C" variable : reserved
    extern int cVariable__Middle; // extern "C" variable : reserved
    extern int cVariableTrail__;  // extern "C" variable : reserved
    extern int cVariableOk;       // extern "C" variable : ok
}

// inline variables
inline std::string _inlineLower{};   // inline variable : reserved
inline std::string _InlineUpper{};   // inline variable : reserved
inline std::string __inlineLead{};   // inline variable : reserved
inline std::string inline__Middle{}; // inline variable : reserved
inline std::string inlineTrail__{};  // inline variable : reserved
inline std::string inlineOk{};       // inline variable : ok

// function prototypes, defined in pedantic.cpp
std::size_t _headerFunctionLower(const std::string& text);   // function : reserved
std::size_t _HeaderFunctionUpper(const std::string& text);   // function : reserved
std::size_t __headerFunctionLead(const std::string& text);   // function : reserved
std::size_t headerFunction__Middle(const std::string& text); // function : reserved
std::size_t headerFunctionTrail__(const std::string& text);  // function : reserved
std::size_t HeaderFunctionOk(const std::string& text);       // function : ok

// function prototype parameters
int HeaderParameters(int _headerParameterLower,   // parameter : ok
                     int _HeaderParameterUpper,   // parameter : reserved
                     int __headerParameterLead,   // parameter : reserved
                     int headerParameter__Middle, // parameter : reserved
                     int headerParameterTrail__,  // parameter : reserved
                     int headerParameterOk,       // parameter : ok
                     int _);                      // parameter : ok

// class names
class _headerClassLower // class : reserved
{
};

class _HeaderClassUpper // class : reserved
{
};

class __headerClassLead // class : reserved
{
};

class HeaderClass__Middle // class : reserved
{
};

class HeaderClassTrail__ // class : reserved
{
};

// members of a class declared in the header
class HeaderClassOk // class : ok
{
public:
    // methods, defined in pedantic.cpp
    [[nodiscard]] int _headerMethodLower() const;   // method : ok
    [[nodiscard]] int _HeaderMethodUpper() const;   // method : reserved
    [[nodiscard]] int __headerMethodLead() const;   // method : reserved
    [[nodiscard]] int headerMethod__Middle() const; // method : reserved
    [[nodiscard]] int headerMethodTrail__() const;  // method : reserved
    [[nodiscard]] int HeaderMethodOk() const;       // method : ok

    // static data members, defined in pedantic.cpp
    static int _headerStaticLower;   // static data member : ok
    static int _HeaderStaticUpper;   // static data member : reserved
    static int __headerStaticLead;   // static data member : reserved
    static int headerStatic__Middle; // static data member : reserved
    static int headerStaticTrail__;  // static data member : reserved
    static int HeaderStaticOk;       // static data member : ok

    // fields
    int _headerFieldLower{};              // field : ok
    std::string _HeaderFieldUpper{};      // field : reserved
    std::vector<int> __headerFieldLead{}; // field : reserved
    double headerField__Middle{};         // field : reserved
    bool headerFieldTrail__{};            // field : reserved
    int HeaderFieldOk{};                  // field : ok
    int _{};                              // field : ok
};

// class template parameters
template <typename _headerTypeLower,   // class template parameter : ok
          typename _HeaderTypeUpper,   // class template parameter : reserved
          typename __headerTypeLead,   // class template parameter : reserved
          typename headerType__Middle, // class template parameter : reserved
          typename headerTypeTrail__,  // class template parameter : reserved
          typename HeaderTypeOk>       // class template parameter : ok
class HeaderTemplate                   // class template : ok
{
public:
    _headerTypeLower Lower{};    // field : ok
    _HeaderTypeUpper Upper{};    // field : ok
    __headerTypeLead Lead{};     // field : ok
    headerType__Middle Middle{}; // field : ok
    headerTypeTrail__ Trail{};   // field : ok
    HeaderTypeOk Ok{};           // field : ok
};

// =============================================================================================
// Named namespace
// =============================================================================================

namespace HeaderScope // namespace : ok
{
inline int _headerScopeLower = 0;   // namespace variable : ok
inline int _HeaderScopeUpper = 0;   // namespace variable : reserved
inline int __headerScopeLead = 0;   // namespace variable : reserved
inline int headerScope__Middle = 0; // namespace variable : reserved
inline int headerScopeTrail__ = 0;  // namespace variable : reserved
inline int HeaderScopeOk = 0;       // namespace variable : ok
inline int _ = 0;                   // namespace variable : ok

[[nodiscard]] int _headerScopeFunctionLower(); // namespace function : ok
} // namespace HeaderScope
