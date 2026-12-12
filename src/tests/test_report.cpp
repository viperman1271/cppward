// Copyright (c) 2026 Michael Filion
// This code is licensed under the MIT License (MIT).
// SPDX-License-Identifier: MIT

#include <catch2/catch_test_macros.hpp>
#include <reporting/report.hpp>

TEST_CASE("Validate hashing works as expected")
{
    CppWard::Report::IncidentInfo info{ 1, CppWard::Report::IncidentType::PedanticUnderscoreGlobal };
    CHECK(info.Hash() == 4294967297);
}
