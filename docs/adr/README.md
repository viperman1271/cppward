# Architecture Decision Records

Significant decisions about cppward are recorded here, one file per decision, named
`NNNN-short-title.md` with the next free number. An accepted ADR is not rewritten; a later ADR
that changes the decision supersedes it and both are marked accordingly.

Each ADR has these sections: Status, Context, Decision, Consequences.

| ADR | Title | Status |
|-----|-------|--------|
| [0001](0001-coding-standards.md) | Coding standards and C++23 | Accepted |
| [0002](0002-linting.md) | Linting the coding standards | Accepted |
| [0003](0003-continuous-integration.md) | Continuous integration | Accepted |
| [0004](0004-plain-enum-in-tests.md) | Plain enum allowed in test inputs | Accepted |
| [0005](0005-vendored-clang-tidy-driver.md) | Vendored clang-tidy driver | Accepted |
| [0006](0006-prebuilt-llvm-in-ci.md) | Prebuilt LLVM in CI | Accepted |
| [0007](0007-sanitizers.md) | Dynamic analysis with sanitizers | Accepted |
| [0008](0008-fuzzing.md) | Fuzzing the checks | Accepted |
