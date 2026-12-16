# 0005. Vendored clang-tidy driver

## Status

Accepted, 2026-12-13.

## Context

cppward ran clang-tidy through `clang::tidy::clangTidyMain` from the `clangTidyMain` library.
That function constructs `llvm::InitLLVM`, which on Windows ignores the `argv` it is given and
reads the process command line again (to get UTF-8 arguments). Arguments cppward adds to `argv`,
such as `--checks=cppward-*`, are therefore lost on Windows. Constructing `InitLLVM` in `main`
as well is not an option: LLVM asserts, in builds with assertions enabled, when it is
constructed twice.

## Decision

- `main` owns the only `llvm::InitLLVM`, constructs it first, then copies `argv` and adds
  cppward's arguments.
- The clang-tidy driver, `clang-tools-extra/clang-tidy/tool/ClangTidyMain.cpp` from the LLVM
  version cppward builds against (23.1.7, tag `llvmorg-23.1.7`), is copied to
  `src/cppward/clang/tidymain.cpp`. It keeps its Apache-2.0 WITH LLVM-exception notice and a
  note listing the changes: no `InitLLVM`, `clangTidyMain` renamed to a file-local
  `tidyMainImpl`, non-relative includes, and a `CppWard::TidyMain` entry point
  (`src/cppward/clang/tidymain.hpp`). No other line is changed.
- `clangTidyMain` is no longer linked: its options are defined again in the copy, and two
  definitions of one `cl::opt` name abort at startup. `CMakeLists.txt` links the libraries
  `clangTidyMain` itself lists (`clangTidy`, the check modules `ClangTidyForceLinker.h` anchors,
  the targets the driver initializes), read from the imported target.
- `ClangTidyForceLinker.h` includes `clang-tidy-config.h`, which LLVM generates and the vcpkg
  package does not install. `CMakeLists.txt` writes it to the build directory, turning each
  option on when `clangTidyMain` links the module that option adds.
- `cmake/lint.cmake` skips the copied file (`VENDORED_FILES`): it follows LLVM's style, not
  `docs/CodingStandards.md`, and reformatting it would make the next update hard to diff.

## Consequences

- Arguments cppward adds are honoured on every platform.
- When the vcpkg baseline moves to a new LLVM version, `tidymain.cpp` must be replaced with the
  driver from the matching release tag and the same changes applied again. A mismatched driver
  may not compile, or may compile and behave differently from the clang-tidy of that version.
- All clang-tidy check modules stay linked, so cppward still offers every standard check.
  Linking only cppward's own module would mean dropping `ClangTidyForceLinker.h`, a further
  change to the copied code.
