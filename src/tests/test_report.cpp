// Copyright (c) 2026 Michael Filion
// This code is licensed under the MIT License (MIT).
// SPDX-License-Identifier: MIT

#include <catch2/catch_test_macros.hpp>
#include <cppward/reporting/report.hpp>

TEST_CASE("Validate hashing works as expected")
{
    using IncidentInfo = CppWard::Report::IncidentInfo;
    using IncidentType = CppWard::Report::IncidentType;

    SECTION("Simple example")
    {
        CHECK(IncidentInfo{ 1, IncidentType::PedanticUnderscoreGlobal }.Hash() == 4294967297ULL);
    }

    SECTION("Location zero leaves only the type in the low bits")
    {
        CHECK(IncidentInfo{ 0, IncidentType::PedanticDoubleUnderscore }.Hash() == 0ULL);
        CHECK(IncidentInfo{ 0, IncidentType::PedanticUnderscoreGlobal }.Hash() == 1ULL);
        CHECK(IncidentInfo{ 0, IncidentType::PedanticUnderscoreUppercase }.Hash() == 2ULL);
    }

    SECTION("Changing the type at the same location")
    {
        CHECK(IncidentInfo{ 1, IncidentType::PedanticDoubleUnderscore }.Hash() == 4294967296ULL);
        CHECK(IncidentInfo{ 1, IncidentType::PedanticUnderscoreUppercase }.Hash() == 4294967298ULL);
    }

    SECTION("Changing the location with the same type")
    {
        CHECK(IncidentInfo{ 2, IncidentType::PedanticUnderscoreGlobal }.Hash() == 8589934593ULL);
        CHECK(IncidentInfo{ 42, IncidentType::PedanticUnderscoreGlobal }.Hash() == 180388626433ULL);
        CHECK(IncidentInfo{ 123456, IncidentType::PedanticUnderscoreGlobal }.Hash() == 530239482494977ULL);
    }

    SECTION("Maximum location keeps all bits")
    {
        CHECK(IncidentInfo{ 0xFFFFFFFFU, IncidentType::PedanticUnderscoreUppercase }.Hash() == 0xFFFFFFFF00000002ULL);
    }

    SECTION("Location and type do not collide when swapped")
    {
        const IncidentInfo first{ 1, IncidentType::PedanticDoubleUnderscore };
        const IncidentInfo second{ 0, IncidentType::PedanticUnderscoreGlobal };
        CHECK(first.Hash() != second.Hash());
    }
}
