// Copyright (c) 2026 Michael Filion
// This code is licensed under the MIT License (MIT).
// SPDX-License-Identifier: MIT

#include <cppward/reporting/report.hpp>

namespace CppWard
{
Report::Report()
    : m_NumErrors{}
{
}

void Report::IncrementErrors()
{
    ++m_NumErrors;
}

} // namespace CppWard
