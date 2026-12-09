# 0001. Coding standards and C++23

## Status

Accepted, 2026-12-09.

## Context

cppward starts as an empty repository. Its author's other C++ projects share one coding standard
(sections 0 to 12 of their `CodingStandards.md`) at C++20. cppward will build custom clang-tidy
checks and has no existing code to keep compatible, so it can start on a newer standard.

## Decision

- cppward adopts the shared coding standard, sections 0 to 12, as `docs/CodingStandards.md`,
  with examples rewritten for this project and references to other workspaces removed.
- The language level is C++23 instead of C++20. Fallible functions return `std::expected`.
- Section 11 (security and key material) is replaced by safety rules that fit a static-analysis
  tool: no undefined behaviour, untrusted input, sanitizers.
- Code that implements clang or LLVM interfaces keeps the names those interfaces require.
- The project namespace is `CppWard`.

## Consequences

- Code moved between cppward and the C++20 projects may need changes where it uses C++23
  features.
- A C++23 feature is used only when MSVC, GCC and Clang all support it.
- Classes deriving from clang-tidy types mix LLVM-style override names with this standard's
  names for everything else.
