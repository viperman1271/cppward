// Copyright (c) 2026 Michael Filion
// This code is licensed under the MIT License (MIT).
// SPDX-License-Identifier: MIT

#pragma once

namespace CppWard
{

/**
 * Runs the clang-tidy driver vendored from LLVM (clang/tidymain.cpp) on the given arguments and
 * returns its exit code.
 *
 * The caller must construct llvm::InitLLVM exactly once, before calling this, and pass the
 * arguments as UTF-8. The driver does not construct InitLLVM itself: on Windows InitLLVM replaces
 * argv with the process command line, which would drop arguments the caller added, and a second
 * InitLLVM asserts in builds with assertions enabled.
 */
[[nodiscard]] int TidyMain(int argc, const char** argv);

} // namespace CppWard
