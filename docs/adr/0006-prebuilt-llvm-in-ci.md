# 0006. Prebuilt LLVM in CI

## Status

Accepted, 2026-12-16. Amends the vcpkg part of [ADR 0003](0003-continuous-integration.md).

## Context

cppward links LLVM and clang-tidy, which vcpkg builds from source. The GitHub runners cannot do
it: `Configure` died after 2 to 2.5 hours on Linux, once with the runner losing contact with the
server. Building the packages on a developer machine and uploading them to the binary cache would
work only if every input of vcpkg's package hash matched, compiler included, and would need a
maintainer to rebuild LLVM for both platforms whenever one changed.

Prebuilt LLVM packages that contain the clang-tidy headers and libraries:

- The archives of the official LLVM releases, for Linux and Windows. On Windows they are Release
  only and use the static C runtime, so they cannot be used for local Debug builds. CI builds only
  Release.
- The apt.llvm.org packages. They are Linux only, and follow a release branch instead of staying on
  a version.

The Chocolatey `llvm` package and the LLVM installers contain only the tools.

## Decision

- Local builds keep building LLVM with vcpkg. In `vcpkg.json` it is now the `llvm` feature, which is
  on by default, so `bootstrap.bat`, `bootstrap.sh` and a plain CMake configure work as before.
- CI turns the default features off and downloads the official archive of the same LLVM version
  (23.1.7). `.github/actions/download-llvm-libraries` pins the version, checks the SHA-256 and sets
  `LLVM_ARCHIVE_DIR`; `Configure` passes the directories in it as `LLVM_DIR` and `Clang_DIR`.
- The archives link zlib and zstd but do not contain them. CI gets both from vcpkg through the
  `llvm-archive` feature.
- CI uses the `x64-windows-static` triplet on Windows. LLVM's CMake package switches the project to
  the static C runtime, and Catch2 has to be built with the same one to link.
- `CMakeLists.txt` loads vcpkg's zstd targets before LLVM. The archive's `Findzstd.cmake` expects the
  static library to be called `zstd_static.lib` on Windows, and vcpkg calls it `zstd.lib`.

## Consequences

- CI no longer needs anyone to build or upload LLVM. The binary cache holds only small packages,
  which CI builds itself when they are missing.
- CI and local builds use different builds of LLVM: other compilers, options and, on Windows, C
  runtime. A problem can show up in only one of them.
- Moving the vcpkg baseline to a new LLVM version also means changing the version and both checksums
  in `.github/actions/download-llvm-libraries/action.yml`, besides replacing the vendored driver
  ([ADR 0005](0005-vendored-clang-tidy-driver.md)). Nothing checks that the versions match.
- Not every LLVM release has both archives: 23.1.8 had none for Windows x64 when this was written.
- Every lint and build job downloads the archive: 1.1 GB on Linux, 262 MB on Windows.
- CI builds only Release, so nothing checks the Debug configuration.
