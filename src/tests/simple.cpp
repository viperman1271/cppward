// Copyright (c) 2026 Michael Filion
// This code is licensed under the MIT License (MIT).
// SPDX-License-Identifier: MIT

int _globalVariable = 0;
int __superglobalVariable = 0;

namespace
{
int _anotherGlobalVariable = 0;
int __anotherGlobalVariable = 0;
} // namespace

class Boo
{
public:
    int __memberVariable{};
};

int main()
{
    return 0;
}
