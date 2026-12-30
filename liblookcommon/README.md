# liblookcommon

What the look packages of this repository share. It is internal to them: its API
may change with every version, and nothing outside the looks should build on it.

So far it holds what the looks' fuzz targets have in common:

| CMake target | What it is |
| --- | --- |
| `lookcommon::testing` | the drivers `ControlLookFuzzer` and `fuzz_window_decorator()`, which turn a fuzz target's input into calls of a look and check what it leaves |
| `lookcommon::fuzz_main` | the `main()` that replays a corpus in every test run, in place of libFuzzer |

Both are static libraries for tests only; no look and no plugin links them. A
look needs the package only to build its fuzz targets.

**Changing the drivers:** the numbers of the methods and the order in which the
arguments are read are the format of the corpora in `lib*look/fuzz/corpus/`. A
new method gets a new number; the existing ones stay.

Why the package exists: [Redundant code in the look packages](../docs/look-redundancy.md).
