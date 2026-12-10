// Copyright (c) 2026 Michael Filion
// This code is licensed under the MIT License (MIT).
// SPDX-License-Identifier: MIT

#pragma once

#include <atomic>

namespace CppWard
{
class Report final
{
public:
    Report();

    Report(const Report&) = delete;
    Report(Report&) = delete;
    Report(Report&&) = delete;

    void IncrementErrors();
    uint32_t GetNumErrors() const { return m_NumErrors.load(); }

private:
    std::atomic<uint32_t> m_NumErrors;
};
}