# 0007. Dynamic analysis with sanitizers

## Status

Accepted, 2026-12-17. Adds a stage to the workflow of [ADR 0003](0003-continuous-integration.md).

## Context

Section 11 of [the coding standards](../CodingStandards.md) requires the tests to run with
AddressSanitizer and UndefinedBehaviorSanitizer before a change is merged, but the build had no
option for it and nothing checked it. The OpenSSF Best Practices criteria also suggest applying a
dynamic analysis tool before each major production release.

## Decision

- The CMake option `CPPWARD_SANITIZE`, off by default, builds cppward and its tests with both
  sanitizers. The first finding ends the program, so the test that caused it fails. MSVC is refused,
  as it has no UndefinedBehaviorSanitizer.
- The `Sanitize` CI job builds with that option on Linux with Clang 20 and runs ctest. It runs for
  every pull request, push to `master` and version tag, after lint. The `CI` check requires it, and
  Deploy needs that check, so a release cannot be created by the workflow unless it passes.
- The tests that run cppward set `ASAN_OPTIONS=allow_user_poisoning=0`. LLVM's `BumpPtrAllocator`
  marks its free memory as poisoned, but only in code compiled with AddressSanitizer. The LLVM
  libraries from [ADR 0006](0006-prebuilt-llvm-in-ci.md) are not, so memory they hand out could stay
  poisoned and be reported when cppward reads it.

## Consequences

- Only cppward's own code and the header code it compiles is instrumented. Most errors inside LLVM
  and Clang are missed, and so is a use of LLVM allocator memory that is out of bounds or already
  released.
- The sanitizers see only what the tests execute, so coverage grows with the tests.
- Windows-only code is not analysed.
- Each run downloads the LLVM archive (1.1 GB) once more.
