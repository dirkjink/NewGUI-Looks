# Conventions

This repository is set up from the template
[cmake-canonical](https://github.com/dirkjink/cmake-canonical) and follows its
conventions. They are stated there and not repeated here:

| What | Where |
| --- | --- |
| The most important conventions on one page | [Conventions](https://dirkjink.github.io/cmake-canonical/project/CONVENTION/) |
| The rules, each with an ID | [Specification](https://dirkjink.github.io/cmake-canonical/spec/) |
| What checks each rule | [Enforcement](https://dirkjink.github.io/cmake-canonical/spec/enforcement/) |
| Reasons, examples and procedures | [Guide](https://dirkjink.github.io/cmake-canonical/guide/) |

A rule ID in this repository, such as `CODE-9`, is a rule of that
specification. A path that begins with `cmake-canonical/`, as in the comments
of the scripts and workflows, is a file of the template's repository.

## In this repository

- The template's examples `libhello`, `hello` and `hello::hello` stand for a
  look's names here: the package and target `libyarulook`, the export
  `yarulook::yarulook`, the namespace `yarulook` and the macros `LIBYARULOOK_*`.
- There is no program package and no nested workspace.
- [liblookcommon](liblookcommon/README.md) holds what the looks share. It
  deviates from two rules:
  [CMK-8](https://dirkjink.github.io/cmake-canonical/spec/cmake/#cmk-8), because
  its libraries are always static, so that each plugin stays a single file, and
  those for tests are named after their part, and
  [TEST-8](https://dirkjink.github.io/cmake-canonical/spec/testing/#test-8),
  because the looks' fuzz targets replay their corpus with its
  `lookcommon::fuzz_main` in place of a `fuzz/regression_main.cpp` of their own.
- [Dependencies](docs/dependencies.md) lists the submodules, and where one
  deviates from the rules.

What to run before a pull request: [CONTRIBUTING.md](CONTRIBUTING.md).
