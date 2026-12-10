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
    int __memberVariable{};             // data member: reserved
};

template<typename _Ty>
class Templated__Class                  // class name : reserved
{
public:
    void g(int _Ty) { }                 // parameter: reserved
    int __templatedMemberVariable{};    // data member: reserved
    int _TemplatedMemberVariable{};     // data member: reserved
};

int main()
{
    return 0;
}
