# 0008. Fuzzing the checks

## Status

Accepted, 2026-12-17. Extends [ADR 0007](0007-sanitizers.md).

## Context

The sanitizers see only what the tests execute, and the tests use a few fixed input files. The
OpenSSF Best Practices criteria count a tool as dynamic analysis only if it varies its inputs, or if
it is a test suite with at least 80% branch coverage. Coverage has not been measured, and the vendored
clang-tidy driver ([ADR 0005](0005-vendored-clang-tidy-driver.md)) has many options the tests never use.

## Decision

- `src/tests/fuzz_checks.cpp` is a libFuzzer target, `cppward_fuzzer`. It is built when
  `CPPWARD_SANITIZE` is on and the compiler is Clang, so it always runs with AddressSanitizer and
  UndefinedBehaviorSanitizer.
- The fuzzer's bytes choose the declarations, nesting and names of a generated C++ program. They are
  not used as source text: Clang would reject nearly all of it, and the findings would mostly be bugs
  in Clang's parser.
- The checks run through clang-tidy's `runClangTidy`, in one process and on an in-memory file system.
- Before the first input, the target checks that a known program gives the expected number of issues,
  so that it cannot pass without running the checks.
- `CPPWARD_SANITIZE` also turns on assertions, in Release builds too: `assert()` in cppward and in the
  LLVM headers it compiles (`-UNDEBUG`), and the checks in libstdc++ (`-D_GLIBCXX_ASSERTIONS`). Wrong
  use of an API then fails the test or the fuzzer run. Published binaries are built without them, and
  the prebuilt LLVM libraries keep the assertions they were built with.
- The target includes `main.cpp`, with `main` renamed, because the checks are defined there. Moving
  them to files of their own would remove the need for it.
- ctest runs the fuzzer for 60 seconds, so the `Sanitize` CI job does too. Every run starts from a new
  random seed. When it fails, CI uploads the input that caused it as the `fuzz-findings` artifact.

## Consequences

- A CI run can fail on a bug that its change did not introduce. The bug is real, but the same run may
  pass when repeated.
- Only code built here guides the fuzzer and is checked by the sanitizers: the LLVM libraries are not
  instrumented. A crash inside them still ends the run.
- It finds crashes and memory errors, not wrong or missing warnings.
- The command line, configuration files and the JSON report are not fuzzed.
- No corpus is kept between runs. A finding worth keeping becomes a regression test.
- New kinds of declarations have to be added to the generator for the fuzzer to reach the checks that
  handle them.
