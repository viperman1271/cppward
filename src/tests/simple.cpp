// Copyright (c) 2026 Michael Filion
// This code is licensed under the MIT License (MIT).
// SPDX-License-Identifier: MIT

#include <tuple>

class _Foo;                             // forward declaration : ignore
extern int _globalVariable;             // extern declaration : ignore

int _globalVariable = 0;                // global variable : reserved
int _GlobalVariable = 0;                // global variable : reserved
int __superglobalVariable = 0;          // global variable : reserved

auto [_bindingLower,                    // global structured binding : reserved
      _BindingUpper,                    // global structured binding : reserved
      __bindingLead,                    // global structured binding : reserved
      binding__Middle,                  // global structured binding : reserved
      bindingTrail__,                   // global structured binding : reserved
      bindingOk] =                      // global structured binding : ok
    std::tuple<int, float, double, bool, char, int>{ 1, 12.1f, 3.0, true, 'c', 6 };

int _functionLower();                   // function : reserved
int _FunctionUpper();                   // function : reserved
int __FunctionDoubleUnderscore();       // function : reserved

namespace
{
int _anotherGlobalVariable = 0;         // scoped variable : ok
int __anotherGlobalVariable = 0;        // scoped variable : reserved
} // namespace

class Boo_Class                         // class name : acceptable
{
public:
    int __memberVariable{};             // data member : reserved
};

template<typename _Ty>                  // typename : reserved
class Templated__Class                  // class name : reserved
{
public:
    void f(_Ty value) {}                // ok
    void g(bool _Value){}               // parameter : reserved
    int __templatedMemberVariable{};    // data member : reserved
    int _TemplatedMemberVariable{};     // data member : reserved
};

class Foo                               // ok
{
public:
    template<class _Ty>                 // typename : reserved
    void TemplatedFunction(_Ty value)   // ok
    {
    }

    template<class Type__Name>          // typename : reserved
    void TemplatedFunction2(Type__Name value) // ok
    {
    }
};

class _Foo                              // class name : reserved
{
public:
    void f(bool value__here){}          // variable : reserved
};

class _littleFoo                        // class name in global namespace : reserved
{
public:
    int _functionLower();               // function : ok
    int _FunctionUpper();               // function : reserved
    int __FunctionDoubleUnderscore();   // function : reserved
};

namespace Something
{
class _Foo                              // class name : reserved
{
};

class _littleFoo                        // class name : ok
{

};
} // namespace Something

// Currently 26 problems in this file (two are doubled)

int main()
{
    Templated__Class<int> a;
    Templated__Class<bool> b;

    Foo foo;
    foo.TemplatedFunction<int>(1);
    foo.TemplatedFunction2<int>(1);

    return 0;
}
