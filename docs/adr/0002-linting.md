# 0002. Linting the coding standards

## Status

Accepted, 2026-12-09.

## Context

[ADR 0001](0001-coding-standards.md) adopted `docs/CodingStandards.md`, but nothing checks it:
every rule depends on the author and the reviewer noticing. Most rules can be checked by tools
that ship with LLVM. A few cannot be checked by any stock tool. cppward has no dependencies yet
and should not take one on only to lint itself.

## Decision

Three layers, all run by one CMake script, `cmake/lint.cmake`, so the only requirements are CMake
(already needed to build), Git and LLVM 20 or newer on `PATH`:

1. **clang-format** (`.clang-format`): layout. Allman braces, braces always inserted, 4 spaces,
   no column limit, unindented namespaces with a named closing brace, case labels at the switch
   level, constructor initialisers one per line with leading commas, pointers bound to the type,
   inner spaces in brace initialisers, at most one blank line, CRLF, and the six include groups.
2. **clang-tidy** (`.clang-tidy`): rules that need the AST. Naming (`readability-identifier-naming`),
   C-style and functional casts, `using namespace`, exactly one of `virtual`/`override`/`final`,
   assignments that belong in the initialiser list, `const` locals and pointers, nested `?:`,
   explicit single-argument constructors, plus the `bugprone`, `cert`, `clang-analyzer` and
   `performance` groups for section 11. Every warning is an error. Methods that override a clang
   or LLVM interface are not renamed, as section 13 requires.
3. **Text checks** in the script for rules no clang tool covers: the copyright header and the
   blank line after it, `#pragma once`, lowercase `.hpp`/`.cpp` file names, plain `enum`, postfix
   `++`/`--`, `///` comments, and em-dashes and emojis in any tracked text file.

It runs with `cmake -P cmake/lint.cmake` or `cmake --build build --target lint`;
`cmake --build build --target format` applies clang-format. clang-tidy uses
`build/compile_commands.json` when the generator writes one (Makefiles, Ninja) and otherwise the
flags from `CMakeLists.txt`, because the Visual Studio generator writes no compilation database.

Deliberately left out:

- `modernize-use-nodiscard`: it flags trivial accessors, which section 6.3 exempts.
- `performance-enum-size`: section 2.4 chooses the underlying type for the wire format, not size.

## Consequences

- These rules are still checked only by review: `auto` restricted to the listed cases (2.1),
  `const` on the pointee side of pointers (2.2), `final` on leaf classes (6.1), member
  initialisation in one place rather than split (6.2), `[[nodiscard]]` (6.3), class layout (6.4),
  and the documentation comment content (8). Writing them as cppward checks would let the project
  lint itself with its own tool.
- The postfix and plain `enum` text checks match on lines with string literals and comments
  stripped; a false positive is silenced by rewriting the line, as there is no suppression syntax.
- A clang-tidy or clang-format older than 20 is rejected, because older versions lack options
  the configurations use (`MainIncludeChar`, `readability-avoid-nested-conditional-operator`).
- Nothing runs the lint automatically yet; it is part of the pre-pull-request checklist until
  continuous integration exists.
