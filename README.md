# cppward

[![CI](https://github.com/viperman1271/cppward/actions/workflows/ci.yml/badge.svg?branch=master)](https://github.com/viperman1271/cppward/actions/workflows/ci.yml)

cppward is a set of custom clang-tidy checks that catch C++ safety bugs.

Status: project scaffold only. The `cppward` executable is a placeholder that returns 0; the
clang-tidy (LLVM) integration and the first checks are not built yet.

## Requirements

- [Git LFS](https://git-lfs.com/) (`git lfs install` once per machine); binary files are stored in LFS
- CMake 3.20 or later
- A C++23 compiler (Visual Studio 2022 17.x on Windows, GCC or Clang on Linux)
- [vcpkg](https://github.com/microsoft/vcpkg). If the `VCPKG_ROOT` environment variable
  points at a vcpkg checkout, that checkout is used. Otherwise the bootstrap scripts clone vcpkg into
  `vcpkg/` at the repository root (ignored by git), bootstrap it once, and reuse it on later runs.

## Build

```bash
./bootstrap.sh          # Linux (bootstrap.bat on Windows)
cmake --build build
```

The bootstrap scripts configure a Debug build into `build/` and let CMake pick its default
generator. All executables and libraries are written to `bin/` (multi-config generators such as
Visual Studio add a `Debug/` or `Release/` subfolder).

Targets: `cppward` (placeholder executable).

## Layout

| Path | Contents |
|------|----------|
| `src/cppward/` | Executable entry point |
| `docs/CodingStandards.md` | How C++ in this repository is written |
| `docs/adr/` | Architecture decision records |
| `vcpkg.json` | vcpkg manifest (no dependencies yet) |
| `vs-chromium-project.txt` | Search configuration for the VsChromium Visual Studio extension |

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md). Every change reaches `master` through a reviewed pull
request, and a human stays in control of every commit, push and merge.

## License

MIT; see [LICENSE](LICENSE).
