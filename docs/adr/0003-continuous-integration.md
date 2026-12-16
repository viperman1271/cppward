# 0003. Continuous integration

## Status

Accepted, 2026-12-09.

## Context

The lint from [ADR 0002](0002-linting.md) and the build run only when a contributor remembers to
run them, and nothing stops a pull request that breaks either from being merged. There is also
no place to download a build of cppward. vcpkg was not pinned: `vcpkg.json` had no baseline and
every machine used whatever vcpkg commit it had cloned.

## Decision

One GitHub Actions workflow, `.github/workflows/ci.yml`, runs on pushes to `master`, pull requests
to `master`, tags named `vX.Y.Z` and manual runs. Its stages run in order, each only if the one
before passed:

1. **Setup**: on tags, checks that `X.Y.Z` matches the version in `CMakeLists.txt` and
   `vcpkg.json`, so a wrong tag stops the run before lint. On other runs it checks nothing.
2. **Lint**: `cmake -P cmake/lint.cmake` on `ubuntu-24.04` and `windows-2025`, with LLVM pinned
   to 20 on Linux (apt.llvm.org) and 22.1.8 on Windows (Chocolatey `llvm`), because the runner's
   MSVC standard library requires Clang 22 or newer. Both configure first
   so clang-tidy sees the LLVM, Clang and vcpkg headers: Linux with Clang, which writes a
   compilation database, and Windows with the Visual Studio generator, which writes
   `build/lint-flags.cmake` instead.
3. **Build**: Release with the default generator of each platform: Windows MSVC, Linux GCC 14
   and Linux Clang 20.
4. **Test**: ctest on the output of each build, on the same runner image. The test for
   `pedantic.cpp` is skipped until it passes.
5. **Deploy**, on pushes only:
   - `master`: the `latest` tag is moved to the commit and the `latest` prerelease's assets are
     replaced, unless `master` has already moved on.
   - `vX.Y.Z` tags: a draft Release with generated notes is created; a human publishes it.

   Assets are the Windows MSVC build (`cppward-windows-x64.zip`) and the Linux Clang build
   (`cppward-linux-x64.tar.gz`), each with `LICENSE` and `README.md`.

A final `CI` job passes only when setup, lint, build and test passed. It is the one check that
`master`'s branch protection requires, so the matrix can change without changing repository
settings.

vcpkg is pinned with a `builtin-baseline` in `vcpkg.json`; CI checks vcpkg out at that commit.
Binaries are cached with vcpkg's `http` provider at
`https://vcpkg.mikefilion.com/{triplet}/{name}/{version}/{sha}`. Every build reads from and
writes to it, authenticated with an `Authorization: Bearer` header from the `VCPKG_CACHE_APIKEY`
secret; builds without the secret, such as pull requests from forks, only read.

A new push to a pull request cancels its previous run; runs on `master` and on tags always finish.

## Consequences

- Resolves the last consequence of ADR 0002: the lint now runs on every pull request.
- Merging is blocked only once a human marks `CI` as a required status check in the repository
  settings.
- Moving the baseline means editing `vcpkg.json`; a local vcpkg clone older than the baseline
  must be updated with `git pull` before configuring.
- Pull requests from the same repository can write to the binary cache, so whoever can push a
  branch can put binaries in it. How vcpkg behaves while the cache server is unreachable has not
  been tested yet.
- The `latest` tag is rewritten on every push to `master`; it must not be used as a version.
- The Windows lint has no compilation database; clang-tidy there gets the include directories and
  definitions of the `cppward` target from `build/lint-flags.cmake`, not per-file flags.
