# NewGUI-Looks

<!-- The build badge shows the required check "Build" on main, not the
     workflow: that also fails for a job on which "Build" does not depend,
     such as the dependency scan, or a macOS job that gets no runner in a
     project that has one and lets "Build" only warn about it (build.yml). -->
[![Build](https://img.shields.io/github/check-runs/dirkjink/NewGUI-Looks/main?nameFilter=Build&label=Build)](https://github.com/dirkjink/NewGUI-Looks/actions/workflows/build.yml?query=branch%3Amain)
[![CodeQL](https://github.com/dirkjink/NewGUI-Looks/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/dirkjink/NewGUI-Looks/actions/workflows/codeql.yml)
[![Docs](https://github.com/dirkjink/NewGUI-Looks/actions/workflows/docs.yml/badge.svg?branch=main)](https://dirkjink.github.io/NewGUI-Looks/)
[![Coverage](https://dirkjink.github.io/NewGUI-Looks/coverage/badge.svg)](https://dirkjink.github.io/NewGUI-Looks/coverage/)
[![OpenSSF Scorecard](https://api.scorecard.dev/projects/github.com/dirkjink/NewGUI-Looks/badge)](https://scorecard.dev/viewer/?uri=github.com/dirkjink/NewGUI-Looks)
[![License](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![C++](https://img.shields.io/badge/C%2B%2B-23-00599C?logo=cplusplus&logoColor=white)](https://en.cppreference.com/w/cpp/23)

Looks for [NewGUI](https://github.com/dirkjink/NewGUI): the drawing of its
controls, its colors and its window frames, as libraries to link and as
plugins to load.

| Look | ID | Package | What it is |
| --- | --- | --- | --- |
| [Yaru](docs/yaru-look.md) | `yaru` | `libyarulook` | the look of the Ubuntu desktop (GTK 4, Ubuntu 24.04), light and dark, with any accent color |

The Yaru look is original code written from measurements of the theme; it
contains no part of Yaru, which is under the GPL.

## Using a look

Without changing the application, as a plugin (it must be built with the same
compiler and NewGUI version as the application, and both must use NewGUI as a
shared library, or [icons on buttons are missing](docs/yaru-look.md#plugin-icons)):

```sh
NGUI_LOOK_PATH=<directory of ngui-look-yaru.so> NGUI_CONTROL_LOOK=yaru NGUI_WINDOW_FRAMES=look <application>
```

Linked into the application:

```cmake
find_package(libyarulook 0.1 CONFIG REQUIRED)
target_link_libraries(app PRIVATE yarulook::yarulook)
```

```cpp
#include <libyarulook/yaru_look.hpp>

yarulook::register_yaru_look(ngui::look::LookRegistry::get_default());
```

## Layout

The workspace follows the P1204R0 layout (Canonical Project Structure): each
look is a package that builds, tests and installs on its own.

```
NewGUI-Looks/
├── CMakeLists.txt            # adds NewGUI, then the packages
├── CMakePresets.json         # includes the policy; presets docs and fuzz with the packages' options
├── CMakePresets.policy.json  # build policy: warnings, -Werror, static/shared, tidy, asan
├── vcpkg.json                # vcpkg manifest: the ports of the tests (feature "tests")
├── vcpkg-configuration.json  # vcpkg registry, pinned to the commit NewGUI uses
├── docs/                     # the documentation: the looks, specification, guide, decision records
├── external/NewGUI/          # NewGUI, a git submodule
├── libyarulook/              # the Yaru look: library and plugin
└── build/                    # everything a build creates; ignored
```

## Quick start

```sh
git submodule update --init --recursive
export VCPKG_ROOT=~/vcpkg                         # vcpkg setup: docs/guide/vcpkg.md
cmake --workflow --preset ci                      # static, Release, -Werror, all tests
cmake --preset tidy && cmake --build --preset tidy   # clang-tidy, findings are errors
```

Every other check and preset, and how to run it locally:
[docs/guide/quality.md](docs/guide/quality.md#locally). CI runs them on
every pull request; [docs/spec/enforcement.md](docs/spec/enforcement.md)
lists each check and the rules it enforces.

## Documentation

The rules are in the **specification** ([docs/spec/](docs/spec/index.md)):
each rule has an ID and names what enforces it, from the
[layout](docs/spec/layout.md) to the [repository](docs/spec/repository.md);
[CONVENTION.md](CONVENTION.md) sums up the most important ones on one page. The
**guide** ([docs/guide/](docs/guide/index.md)) explains them and leads by
task to what to read: [adding code](docs/guide/adding-a-package.md),
[dependencies](docs/guide/dependencies.md), [releasing](docs/guide/releasing.md)
and more. How to contribute: [CONTRIBUTING.md](CONTRIBUTING.md). License:
[MIT](LICENSE), stated in every file ([licensing](docs/guide/licensing.md)). The docs
site, with the test evidence, the coverage report and the API reference,
is published at <https://dirkjink.github.io/NewGUI-Looks/>.
