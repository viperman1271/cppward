// Copyright (c) 2026 Michael Filion
// This code is licensed under the MIT License (MIT).
// SPDX-License-Identifier: MIT

int _globalVariable = 0;                // global variable : reserved
int _GlobalVariable = 0;                // global variable : reserved
int __superglobalVariable = 0;          // global variable : reserved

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
};

class _Foo                              // class name : reserved
{
public:
    void f(bool value__here){}          // variable : reserved
};

class _littleFoo                        // class name in global namespace : reserved
{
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

// Currently 15 problems in this file

int main()
{
    Templated__Class<int> a;
    Templated__Class<bool> b;
    return 0;
}
