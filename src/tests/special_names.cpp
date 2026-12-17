// Copyright (c) 2026 Michael Filion
// This code is licensed under the MIT License (MIT).
// SPDX-License-Identifier: MIT

// Functions whose name is not an identifier. The checks must skip them and go on to the rest of the file.

class Special
{
public:
    Special();                                      // constructor : ok
    explicit Special(int value);                    // constructor : ok
    ~Special();                                     // destructor : ok

    template <typename Type>
    explicit Special(Type* value);                  // constructor template : ok

    Special& operator=(const Special& other);       // assignment operator : ok
    int operator()(int value) const;                // call operator : ok
    explicit operator bool() const;                 // conversion function : ok

    int __memberVariable{};                         // data member : reserved
};

bool operator==(const Special& left, const Special& right); // operator : ok

unsigned long long operator""_unit(unsigned long long value); // literal operator : ok

template <typename Type>
class Holder                                        // class name : ok
{
public:
    explicit Holder(Type value);                    // constructor : ok
};

Holder(const char*) -> Holder<int>;                 // deduction guide : ok

int _FunctionUpper();                               // function : reserved
