// Copyright (c) 2026 Michael Filion
// This code is licensed under the MIT License (MIT).
// SPDX-License-Identifier: MIT

#pragma once

#include <cppward/utils/hash.hpp>

#include <atomic>
#include <unordered_set>

namespace CppWard
{
class Report final
{
public:
    enum class IncidentType : std::uint32_t
    {
        PedanticDoubleUnderscore,
        PedanticUnderscoreGlobal,
        PedanticUnderscoreUppercase
    };

    struct IncidentInfo
    {
        std::uint32_t Location;
        IncidentType Type;

        std::uint64_t Hash() const
        {
            return static_cast<std::uint64_t>(Location) << 32 | static_cast<uint64_t>(Type);
        }

        bool operator==(const IncidentInfo&) const = default;

        struct Hasher
        {
            std::size_t operator()(const IncidentInfo& info) const noexcept
            {
                return static_cast<std::size_t>(info.Hash());
            }
        };
    };

public:
    Report();

    Report(const Report&) = delete;
    Report(Report&) = delete;
    Report(Report&&) = delete;

    void IncrementErrors();
    uint32_t GetNumErrors() const { return m_NumErrors.load(); }

    void AddIncident(std::uint32_t location, IncidentType type)
    {
        m_RecordedChecks.emplace(location, type);
    }

    [[nodiscard]] bool Exists(std::uint32_t location, IncidentType type) const
    {
        return m_RecordedChecks.find({ location, type }) != m_RecordedChecks.end();
    }

private:
    std::atomic<uint32_t> m_NumErrors;

    std::unordered_set<IncidentInfo, IncidentInfo::Hasher> m_RecordedChecks;
};
} // namespace CppWard
