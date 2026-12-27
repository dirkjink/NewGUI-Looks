# Dependencies

The submodules of this repository. The rules for them are the
[template's](https://dirkjink.github.io/cmake-canonical/spec/dependencies/).

| Path | Version | Commit | License | Upstream | Linked by |
| --- | --- | --- | --- | --- | --- |
| external/NewGUI | 0.1.0, untagged (main of 2026-12-27) | 49c27d776bd8f89ec09b15c85126803397136dbb | MIT | https://github.com/dirkjink/NewGUI.git | libyarulook, libadwaitalook (library PUBLIC, plugin PRIVATE) |

NewGUI deviates from
[DEP-15](https://dirkjink.github.io/cmake-canonical/spec/dependencies/#dep-15):
the look needs an interface version (28) that no release tag has yet. The pin
moves to a tag with the first release that has it.

*Commit* is the full SHA that `git submodule status` shows. *Linked by* names
the packages that link the dependency.

The ports from vcpkg are in `vcpkg.json`.
