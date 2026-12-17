# cppward

[![OpenSSF Best Practices](https://www.bestpractices.dev/projects/18255/badge)](https://www.bestpractices.dev/projects/18255)
[![CI](https://github.com/viperman1271/cppward/actions/workflows/ci.yml/badge.svg?branch=master)](https://github.com/viperman1271/cppward/actions/workflows/ci.yml)

cppward finds C++ safety bugs that compilers accept without complaint. It is a command-line tool
that reads your source code, without running it, and prints a warning at each problem. It is built
on [clang-tidy](https://clang.llvm.org/extra/clang-tidy/) and adds its own checks to the standard
ones.

Status: early development (0.1.0). The current checks find reserved identifiers: names such as
`_Foo` or `my__name` that the C++ standard reserves for the compiler and standard library. Using
one makes a program ill-formed or its behavior undefined, usually without a diagnostic.

## Get cppward

Download the latest build of `master` from the
[`latest` release](https://github.com/viperman1271/cppward/releases/tag/latest), or a numbered
version, once there is one, from the [releases page](https://github.com/viperman1271/cppward/releases):

| Platform | File |
|----------|------|
| Windows x64 | `cppward-windows-x64.zip` |
| Linux x64 | `cppward-linux-x64.tar.gz` |

On any other platform, or to change the code, [build it from source](#build-from-source).

## Quick start

Check one file, passing compiler options after `--`:

```bash
cppward example.cpp -- -std=c++23
```

Check a file of a project that has a `compile_commands.json` in `build/`:

```bash
cppward -p build src/example.cpp
```

## Reference

### Input

```
cppward [options] <source>... [-- <compiler options>]
```

- `<source>...`: one or more C++ source files. Headers they include are checked too, except
  system headers.
- Compiler options come from `--`, or from a `compile_commands.json` in the directory given with
  `-p`, or else in the source file's directory or one of its parents. If there is none, cppward
  says so and continues without compiler options.
- A `.clang-tidy` file in the source file's directory or one of its parents is read as clang-tidy
  reads it.

cppward adds these options. `--help` does not list them.

| Option | Effect |
|--------|--------|
| `--report=<path>` | Write a [JSON report](#json-report). Missing directories are created and an existing file is replaced. Use an absolute path or one that includes a directory, such as `out/report.json`. |
| `--verbose` | Print the arguments passed to clang-tidy to standard error |

All clang-tidy options work as well; `cppward --help` lists them, and the
[clang-tidy documentation](https://clang.llvm.org/extra/clang-tidy/) describes them. The most
useful ones:

| Option | Effect |
|--------|--------|
| `--checks=<globs>` | Choose the checks to run. Without it, cppward uses `--checks=cppward-*`, added to the checks in `.clang-tidy`. With it, include `cppward-*` yourself to keep the cppward checks. |
| `--warnings-as-errors=<globs>` | Treat matching warnings as errors, so that the exit code is 1 |
| `--header-filter=<regex>` | Of the headers, only show warnings from those whose name matches. Warnings in the source files themselves are always shown. |
| `--list-checks` | List the enabled checks and exit |

### Checks

| Check | Warns about |
|-------|-------------|
| `cppward-pedantic-identifier-naming` | Names containing `__`, in any scope |
| `cppward-pedantic-underscore-uppercase-naming` | Names starting with `_` and an uppercase letter, in any scope |
| `cppward-pedantic-global-naming` | Other names starting with `_`, in the global namespace |

All three cover variables, functions, classes, structs, unions and structured bindings. The first
two also cover data members, function parameters, and the template parameters of classes and
functions. Enumerations, type aliases, namespaces and macros are not checked yet.

A name that breaks several rules gets one warning, from the first matching check in the table. To
silence a warning, use clang-tidy's `// NOLINT` comments.

### Output

Warnings go to standard output, in clang-tidy's format:

```
/path/to/example.cpp:1:5: warning: '_count' is reserved: identifiers beginning with '_' are reserved in the global namespace [cppward-pedantic-global-naming]
    1 | int _count = 0;
      |     ^
```

Statistics and usage errors go to standard error.

| Exit code | Meaning |
|-----------|---------|
| 0 | The run completed. There may be warnings. |
| 1 | Invalid usage, a compiler error in the checked code, or a warning treated as an error |
| Other | Unexpected error, such as a report directory that cannot be created |

#### JSON report

```json
{
    "date": "2026/12/16 15:25:57",
    "total_issues": 2
}
```

| Field | Type | Meaning |
|-------|------|---------|
| `date` | string | Local time at the end of the run, as `YYYY/MM/DD HH:MM:SS` |
| `total_issues` | number | Problems found by the `cppward-*` checks in all the files of the run. It includes warnings that are not shown because of `NOLINT` or `--header-filter`, and excludes compiler errors and other clang-tidy checks. |

## Build from source

Requirements:

- [Git LFS](https://git-lfs.com/) (`git lfs install` once per machine); binary files are stored in LFS
- CMake 3.20 or later
- A C++23 compiler (Visual Studio 2022 17.x on Windows, GCC or Clang on Linux)
- [vcpkg](https://github.com/microsoft/vcpkg). If the `VCPKG_ROOT` environment variable
  points at a vcpkg checkout, that checkout is used. Otherwise the bootstrap scripts clone vcpkg into
  `vcpkg/` at the repository root (ignored by git), bootstrap it once, and reuse it on later runs.

```bash
git clone https://github.com/viperman1271/cppward.git
cd cppward
./bootstrap.sh          # Linux (bootstrap.bat on Windows)
cmake --build build
ctest --test-dir build -C Debug
```

The first bootstrap builds LLVM from source through vcpkg, which takes a long time. The bootstrap
scripts configure a Debug build into `build/` and let CMake pick its default generator. All
executables and libraries are written to `bin/` (multi-config generators such as Visual Studio add
a `Debug/` or `Release/` subfolder).

On Linux, configure with `-DCPPWARD_SANITIZE=ON` to build cppward and its tests with
AddressSanitizer and UndefinedBehaviorSanitizer. Any finding fails the test that caused it. CI does
this for every pull request and release ([ADR 0007](docs/adr/0007-sanitizers.md)).

With Clang, that build also has a fuzzer, `cppward_fuzzer`, which runs the checks on generated
programs. ctest runs it for one minute ([ADR 0008](docs/adr/0008-fuzzing.md)). To run it for longer,
or to reproduce a finding and print the program that caused it:

```bash
export ASAN_OPTIONS=allow_user_poisoning=0
bin/cppward_fuzzer -max_len=512 -max_total_time=3600
CPPWARD_FUZZ_PRINT=1 bin/cppward_fuzzer crash-<hash>
```

## Layout

| Path | Contents |
|------|----------|
| `src/cppward/` | The `cppward` executable: checks, report and clang-tidy driver |
| `src/tests/` | Tests and their input files |
| `docs/CodingStandards.md` | How C++ in this repository is written |
| `docs/adr/` | Architecture decision records |
| `vcpkg.json` | vcpkg manifest |
| `vs-chromium-project.txt` | Search configuration for the VsChromium Visual Studio extension |

## Feedback

Report bugs and suggest enhancements as
[GitHub issues](https://github.com/viperman1271/cppward/issues), in English. Search the existing
issues first.

- For a bug, include the output of `cppward --version`, your platform, the full command, the
  smallest source file that shows the problem, and what you expected instead.
- For an enhancement, describe the problem it solves. For a new check, include an example of code
  it should warn about and one it should accept.

## Contributing

Contributions are made through GitHub pull requests:

1. For a large change, open an issue first to discuss it.
2. Fork the repository and create a branch from `master`.
3. Make the change, following the [coding standards](docs/CodingStandards.md), then build, test
   and lint it.
4. Open a pull request against `master`. CI must pass, and a reviewer reads the whole change.
5. Once every comment is resolved, a human squashes and merges it.

[CONTRIBUTING.md](CONTRIBUTING.md) has the full process and requirements. Documentation, issues,
code comments and reviews are in English.

## License

MIT; see [LICENSE](LICENSE).
