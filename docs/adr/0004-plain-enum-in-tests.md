# 0004. Plain enum allowed in test inputs

## Status

Accepted, 2026-12-10.

## Context

Section 2.4 of `docs/CodingStandards.md` requires `enum class`, and the text step of
`cmake/lint.cmake` ([ADR 0002](0002-linting.md)) rejects every plain `enum`, with no suppression
syntax. The files under `src/tests/` are inputs for cppward's checks, not project code. The
reserved identifier checks must see plain enums, because the enumerators of a plain enum are
declared in the enclosing scope: `enum E { _lower };` at global scope puts a reserved name in the
global namespace, a case that `enum class` cannot produce.

## Decision

The plain `enum` text check skips every C++ file under `src/tests/`. All other lint rules still
apply there.

The exemption is by path rather than by a per-line marker: it keeps the script simple and test
inputs free of lint annotations.

## Consequences

- Test inputs can declare plain enums and their enumerators in any scope.
- Component tests added to `src/tests/` later (`test_<component>.cpp`, section 10) are exempt as
  well, so a plain `enum` in them is caught only by review. If that becomes a problem, a later ADR
  can narrow the exemption, for example to a subfolder that holds only check inputs.
