# Project size

How large NewGUI-Looks is: [the number of code files and lines of code over everything](#all-code-files), [how they
divide into productive code and test code](#productive-code-and-test-code), [the 20 largest
files](#the-20-largest-files) and [the ten directories with the most files](#the-ten-directories-with-the-most-files).
The other files with more than 1,000 lines have [a table of their own](#the-other-files-with-more-than-1000-lines). The
page is a snapshot: it describes commit `a4ad14b1` (2026-12-31) and is not updated automatically.

## All code files

| Language      |     Files |        Code | Share of the code |   Comments |     Blanks |
|---------------|----------:|------------:|------------------:|-----------:|-----------:|
| C++           |       889 |     185,038 |            78.3 % |     31,490 |     19,150 |
| C++ Header    |       327 |      23,181 |             9.8 % |      9,405 |      4,298 |
| Python        |       119 |      15,847 |             6.7 % |        785 |      2,385 |
| CMake         |       132 |       4,019 |             1.7 % |      1,387 |        629 |
| Shell         |       106 |       3,418 |             1.4 % |        965 |        428 |
| C             |        15 |       2,428 |             1.0 % |        137 |        174 |
| Dockerfile    |        55 |         892 |             0.4 % |        461 |        170 |
| Java          |         2 |         533 |             0.2 % |         16 |         31 |
| Rust          |         1 |         459 |             0.2 % |         14 |         29 |
| Objective-C   |         1 |         265 |             0.1 % |          8 |         14 |
| BBC BASIC (1) |         1 |          86 |             0.0 % |          0 |          0 |
| QML           |         1 |          32 |             0.0 % |          6 |          9 |
| Assembly      |         1 |          24 |             0.0 % |          0 |          1 |
| **Total**     | **1,650** | **236,222** |         **100 %** | **44,674** | **27,318** |

(1) A single file for RISC OS, `libriscoslook/tools/measure/controls.bas`. tokei takes it for Visual Basic because of
its name and lists it as "VB6/VBA". The total that tokei prints has 15 more comment lines: the documentation in the Rust
file, which it counts as Markdown.

The table without the shares can be reproduced with:

```sh
types='C++,C++ Header,Python,CMake,Shell,C,Dockerfile,Rust,Java,Objective-C,VB6/VBA,QML,GNU Style Assembly'
tokei --exclude external --types "$types" .
```

## Productive code and test code

The same files by what they are for. For every 100 lines of productive code there are 70 lines of test code. The shares
are rounded, so that they do not add up exactly.

| Kind                |     Files |        Code | Share of the code |   Comments |     Blanks |
|---------------------|----------:|------------:|------------------:|-----------:|-----------:|
| **Productive code** |   **812** | **120,950** |        **51.2 %** | **19,726** | **17,552** |
| Looks               |       798 |     119,037 |            50.4 % |     19,022 |     17,216 |
| Shared library      |        14 |       1,913 |             0.8 % |        704 |        336 |
| **Test code**       |   **398** |  **85,054** |        **36.0 %** | **21,074** |  **5,748** |
| Functional tests    |       193 |      78,155 |            33.1 % |     16,440 |      4,208 |
| Unit tests          |        63 |       3,683 |             1.6 % |      1,248 |        668 |
| Test library        |        20 |       1,728 |             0.7 % |        396 |        262 |
| Fuzz tests          |       122 |       1,488 |             0.6 % |      2,990 |        610 |
| **Build and tools** |   **440** |  **30,218** |        **12.8 %** |  **3,874** |  **4,018** |
| Measuring tools     |       311 |      26,223 |            11.1 % |      2,500 |      3,392 |
| Build files         |       129 |       3,995 |             1.7 % |      1,374 |        626 |
| **Total**           | **1,650** | **236,222** |         **100 %** | **44,674** | **27,318** |

- *Looks*: the 62 packages `lib<look>look/lib<look>look/` without their tests.
- *Shared library*: `liblookcommon/liblookcommon/` without `testing/`.
- *Functional tests*: the C++ files under `tests/` of every package.
- *Unit tests*: the `*.test.cpp` files next to the code.
- *Test library*: `liblookcommon/liblookcommon/testing/`, the helpers and fuzz drivers that the tests of all looks
  share. The test kit of NewGUI counts as productive code there, because applications use it; this one is only for the
  looks.
- *Fuzz tests*: the `*.fuzz.cpp` files next to the code. Each only names its look; the drivers are in the test library.
- *Measuring tools*: `tools/` of 55 looks, the programs and scripts that measured the original themes. They are not part
  of the build.
- *Build files*: `CMakeLists.txt` of the root and of every package, and `liblookcommon/cmake/`.

## How it was counted

- Tool: [tokei](https://github.com/XAMPPRocky/tokei) 14.0.0, run in the repository root. tokei respects
  `.gitignore`, so build trees (`build/`, `vcpkg_installed/`) and the generated site pages are not counted.
  It also skips hidden directories, here the scripts in `.github/`. The submodule `external/NewGUI` is left out: it has
  [a page of its own](https://github.com/dirkjink/NewGUI/blob/main/docs/project-size.md).
- Languages: all programming languages that tokei finds. Data and markup are left out: JSON, TOML, YAML, Markdown and
  the templates `*.in`.
- "Code" is tokei's code column. A line that holds code and a trailing comment counts as code. A line that holds only a
  comment (Doxygen blocks included) counts as a comment.
- The 30 files with more than 1,000 lines hold 36,596 of all lines of code (15.5 %).

The two rankings of the files can be reproduced with `types` from above:

```sh
ranking() {
  tokei --exclude external --output json --types "$types" . \
    | jq -r '[to_entries[] | select(.key != "Total") | .value.reports[]
             | {code: .stats.code, name: (.name | ltrimstr("./"))}]
             | sort_by(-.code, .name) | .[] | "\(.code)\t\(.name)"' \
    | grep -E '\.(cpp|hpp)$' | grep -v '/tools/'
}
test_code='/tests/|/testing/|\.(test|fuzz)\.cpp$'
ranking | grep -vE "$test_code" | head -n 20  # productive code
ranking | grep -E "$test_code" | head -n 20   # test code
```

## The 20 largest files

Productive code and test code have a table each, because the tests would fill a common one alone.

### Productive code

Kind: *look* is code of a look; no file of `liblookcommon` is among them. The 20 files hold 13,462 lines, 11.1 % of the
productive code.

|  # | File                                                                                                                                                                                    | Kind | Code | Comments | Blanks |
|---:|-----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|------|-----:|---------:|-------:|
|  1 | [`libelementarylook/libelementarylook/elementary_control_look.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libelementarylook/libelementarylook/elementary_control_look.cpp) | look |  780 |       74 |     81 |
|  2 | [`libambiancelook/libambiancelook/ambiance_control_look.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libambiancelook/libambiancelook/ambiance_control_look.cpp)             | look |  740 |       76 |     78 |
|  3 | [`libadwaitalook/libadwaitalook/adwaita_control_look.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libadwaitalook/libadwaitalook/adwaita_control_look.cpp)                   | look |  735 |       70 |     74 |
|  4 | [`libclearlookslook/libclearlookslook/clearlooks_control_look.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libclearlookslook/libclearlookslook/clearlooks_control_look.cpp) | look |  727 |       67 |     75 |
|  5 | [`libyarulook/libyarulook/yaru_control_look.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libyarulook/libyarulook/yaru_control_look.cpp)                                     | look |  709 |       58 |     71 |
|  6 | [`libdeepinlook/libdeepinlook/deepin_control_look.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libdeepinlook/libdeepinlook/deepin_control_look.cpp)                         | look |  694 |       68 |     76 |
|  7 | [`libhumanlook/libhumanlook/human_control_look.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libhumanlook/libhumanlook/human_control_look.cpp)                               | look |  694 |       59 |     69 |
|  8 | [`libgreybirdlook/libgreybirdlook/greybird_control_look.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libgreybirdlook/libgreybirdlook/greybird_control_look.cpp)             | look |  687 |       66 |     76 |
|  9 | [`libmentalook/libmentalook/menta_control_look.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libmentalook/libmentalook/menta_control_look.cpp)                               | look |  683 |       67 |     76 |
| 10 | [`liboxygenlook/liboxygenlook/oxygen_control_look.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/liboxygenlook/liboxygenlook/oxygen_control_look.cpp)                         | look |  681 |       58 |     75 |
| 11 | [`libnimbuslook/libnimbuslook/nimbus_control_look.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libnimbuslook/libnimbuslook/nimbus_control_look.cpp)                         | look |  664 |       64 |     69 |
| 12 | [`libcosmiclook/libcosmiclook/cosmic_control_look.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libcosmiclook/libcosmiclook/cosmic_control_look.cpp)                         | look |  659 |       57 |     81 |
| 13 | [`libbreezelook/libbreezelook/breeze_control_look.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libbreezelook/libbreezelook/breeze_control_look.cpp)                         | look |  647 |       74 |     79 |
| 14 | [`libcruxlook/libcruxlook/crux_control_look.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libcruxlook/libcruxlook/crux_control_look.cpp)                                     | look |  642 |       62 |     67 |
| 15 | [`libmintlook/libmintlook/mint_control_look.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libmintlook/libmintlook/mint_control_look.cpp)                                     | look |  636 |       63 |     74 |
| 16 | [`libnumixlook/libnumixlook/numix_control_look.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libnumixlook/libnumixlook/numix_control_look.cpp)                               | look |  628 |       71 |     79 |
| 17 | [`libplastiklook/libplastiklook/plastik_control_look.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libplastiklook/libplastiklook/plastik_control_look.cpp)                   | look |  627 |       64 |     64 |
| 18 | [`libkeramiklook/libkeramiklook/keramik_control_look.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libkeramiklook/libkeramiklook/keramik_control_look.cpp)                   | look |  619 |       61 |     66 |
| 19 | [`libukuilook/libukuilook/ukui_control_look.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libukuilook/libukuilook/ukui_control_look.cpp)                                     | look |  609 |       69 |     74 |
| 20 | [`libmetallook/libmetallook/metal_control_look.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libmetallook/libmetallook/metal_control_look.cpp)                               | look |  601 |       64 |     70 |

### Test code

Kind: *functional test* is a file under `tests/` of a package. The 20 files hold 26,260 lines, 30.9 % of the test
code.

|  # | File                                                                                                                                              | Kind            |  Code | Comments | Blanks |
|---:|---------------------------------------------------------------------------------------------------------------------------------------------------|-----------------|------:|---------:|-------:|
|  1 | [`libthinicelook/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libthinicelook/tests/look/driver.cpp)                 | functional test | 1,956 |      212 |     47 |
|  2 | [`libmistlook/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libmistlook/tests/look/driver.cpp)                       | functional test | 1,748 |      211 |     46 |
|  3 | [`libaftersteplook/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libaftersteplook/tests/look/driver.cpp)             | functional test | 1,677 |      233 |     52 |
|  4 | [`libqtcurvelook/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libqtcurvelook/tests/look/driver.cpp)                 | functional test | 1,571 |      269 |     55 |
|  5 | [`libkde2look/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libkde2look/tests/look/driver.cpp)                       | functional test | 1,415 |      203 |     45 |
|  6 | [`libwindowmakerlook/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libwindowmakerlook/tests/look/driver.cpp)         | functional test | 1,403 |      212 |     45 |
|  7 | [`libicewmlook/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libicewmlook/tests/look/driver.cpp)                     | functional test | 1,399 |      218 |     45 |
|  8 | [`libnimbuslook/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libnimbuslook/tests/look/driver.cpp)                   | functional test | 1,326 |      263 |     50 |
|  9 | [`libplastiklook/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libplastiklook/tests/look/driver.cpp)                 | functional test | 1,284 |      256 |     48 |
| 10 | [`libkeramiklook/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libkeramiklook/tests/look/driver.cpp)                 | functional test | 1,262 |      254 |     47 |
| 11 | [`libkde1look/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libkde1look/tests/look/driver.cpp)                       | functional test | 1,171 |      197 |     47 |
| 12 | [`libsyllablelook/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libsyllablelook/tests/look/driver.cpp)               | functional test | 1,149 |      214 |     50 |
| 13 | [`libgrandcanyonlook/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libgrandcanyonlook/tests/look/driver.cpp)         | functional test | 1,141 |      221 |     53 |
| 14 | [`libaginggorillalook/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libaginggorillalook/tests/look/driver.cpp)       | functional test | 1,130 |      226 |     53 |
| 15 | [`libfusionlook/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libfusionlook/tests/look/driver.cpp)                   | functional test | 1,116 |      241 |     46 |
| 16 | [`libgliderlook/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libgliderlook/tests/look/driver.cpp)                   | functional test | 1,114 |      215 |     51 |
| 17 | [`libenlightenment16look/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libenlightenment16look/tests/look/driver.cpp) | functional test | 1,108 |      216 |     47 |
| 18 | [`libmetallook/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libmetallook/tests/look/driver.cpp)                     | functional test | 1,100 |      249 |     46 |
| 19 | [`libcruxlook/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libcruxlook/tests/look/driver.cpp)                       | functional test | 1,098 |      209 |     48 |
| 20 | [`libwaimealook/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libwaimealook/tests/look/driver.cpp)                   | functional test | 1,092 |      232 |     52 |

## The other files with more than 1,000 lines

NewGUI-Looks has no limit for the size of a file, unlike NewGUI with its 1,000 lines
([ADR-149](https://github.com/dirkjink/NewGUI/blob/main/docs/adr/149-file-size-limit.md)). Besides the 20 files of
test code above, these would exceed it; they are test code as well:

|  # | File                                                                                                                                    | Kind            |  Code | Comments | Blanks |
|---:|-----------------------------------------------------------------------------------------------------------------------------------------|-----------------|------:|---------:|-------:|
| 21 | [`libescolook/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libescolook/tests/look/driver.cpp)             | functional test | 1,081 |      218 |     51 |
| 22 | [`libsmokeylook/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libsmokeylook/tests/look/driver.cpp)         | functional test | 1,081 |      211 |     52 |
| 23 | [`liboceandreamlook/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/liboceandreamlook/tests/look/driver.cpp) | functional test | 1,039 |      207 |     50 |
| 24 | [`libopenboxlook/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libopenboxlook/tests/look/driver.cpp)       | functional test | 1,032 |      217 |     46 |
| 25 | [`libsawfishlook/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libsawfishlook/tests/look/driver.cpp)       | functional test | 1,023 |      206 |     46 |
| 26 | [`libgemlook/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libgemlook/tests/look/driver.cpp)               | functional test | 1,022 |      237 |     45 |
| 27 | [`liboroboruslook/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/liboroboruslook/tests/look/driver.cpp)     | functional test | 1,021 |      222 |     49 |
| 28 | [`libfluxboxlook/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libfluxboxlook/tests/look/driver.cpp)       | functional test | 1,018 |      209 |     47 |
| 29 | [`libworkbenchlook/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libworkbenchlook/tests/look/driver.cpp)   | functional test | 1,015 |      232 |     46 |
| 30 | [`libxfcelook/tests/look/driver.cpp`](https://github.com/dirkjink/NewGUI-Looks/blob/main/libxfcelook/tests/look/driver.cpp)             | functional test | 1,004 |      202 |     44 |

## The ten directories with the most files

The files of the languages above, counted in the directory that holds them: a subdirectory counts on its own. "Code" is
the sum of their lines of code.

|  # | Directory                                                                                                                       | Files |  Code |
|---:|---------------------------------------------------------------------------------------------------------------------------------|------:|------:|
|  1 | [`liblookcommon/liblookcommon/testing`](https://github.com/dirkjink/NewGUI-Looks/tree/main/liblookcommon/liblookcommon/testing) |    18 | 1,668 |
|  2 | [`liblookcommon/liblookcommon`](https://github.com/dirkjink/NewGUI-Looks/tree/main/liblookcommon/liblookcommon)                 |    14 | 1,913 |
|  3 | [`libnimbuslook/libnimbuslook`](https://github.com/dirkjink/NewGUI-Looks/tree/main/libnimbuslook/libnimbuslook)                 |    12 | 2,321 |
|  4 | [`liboxygenlook/liboxygenlook`](https://github.com/dirkjink/NewGUI-Looks/tree/main/liboxygenlook/liboxygenlook)                 |    12 | 2,230 |
|  5 | [`libkeramiklook/libkeramiklook`](https://github.com/dirkjink/NewGUI-Looks/tree/main/libkeramiklook/libkeramiklook)             |    12 | 2,109 |
|  6 | [`libclearlookslook/libclearlookslook`](https://github.com/dirkjink/NewGUI-Looks/tree/main/libclearlookslook/libclearlookslook) |    12 | 2,101 |
|  7 | [`libcruxlook/libcruxlook`](https://github.com/dirkjink/NewGUI-Looks/tree/main/libcruxlook/libcruxlook)                         |    12 | 2,094 |
|  8 | [`libplastiklook/libplastiklook`](https://github.com/dirkjink/NewGUI-Looks/tree/main/libplastiklook/libplastiklook)             |    12 | 2,083 |
|  9 | [`libqtcurvelook/libqtcurvelook`](https://github.com/dirkjink/NewGUI-Looks/tree/main/libqtcurvelook/libqtcurvelook)             |    12 | 2,050 |
| 10 | [`libhumanlook/libhumanlook`](https://github.com/dirkjink/NewGUI-Looks/tree/main/libhumanlook/libhumanlook)                     |    12 | 2,035 |

The ten hold 128 of the 1,650 files (8 %), which lie in 504 directories. Of directories with the same number of files,
the one with more lines of code comes first. In 60 of the 62 looks the directory with the sources has 12
files, so that places 3 to 10 go to those with the most lines of code.

The same tokei output gives this ranking:

```sh
tokei --exclude external --output json --types "$types" . \
  | jq -r '[to_entries[] | select(.key != "Total") | .value.reports[]
           | {code: .stats.code, dir: (.name | ltrimstr("./") | split("/")[:-1] | join("/"))}]
           | group_by(.dir) | map({dir: .[0].dir, files: length, code: (map(.code) | add)})
           | sort_by(-.files, -.code) | .[:10][] | "\(.files)\t\(.code)\t\(.dir)"'
```

## How CI checks the size

It does not. The job "File size" of NewGUI has no counterpart here, and nothing keeps this page up to date.

## Observations

- All 30 files with more than 1,000 lines are the tests of a look's controls, `tests/look/driver.cpp`. The 62
  files of this name hold 58,900 lines, a quarter of all lines of code.
- The 20 largest files of productive code are all the `<look>_control_look.cpp` of a look, which draws its controls.
  With at most 780 lines they are smaller than every file in the table of the test code.
- A look has 3,707 lines of code on average, tests and measuring tools included. The largest is `libthinicelook` with
  4,885, the smallest `libctwmlook` with 1,121. `libctwmlook` and `libfvwmlook` are also the two looks with fewer than
  12 source files.
- `liblookcommon` has 6,138 lines, its tests and the test library included: 2.6 % of all lines.
- Before the looks shared code (commit `9e9a6f27`, 2026-12-30), there were 324,734 lines of code in 1,728 files, and 39
  files had more than 1,000 lines. That is 88,512 lines (27 %) less now. [Redundant code in the look
  packages](look-redundancy.md) says where they went.
- The largest files of the languages that are not in the tables are `libcosmiclook/tools/measure/src/main.rs` (Rust,
  459), `libos2warplook/tools/measure/controls.c` (C, 352) and `libelementarylook/tools/measure/measure.py` (Python,
  343).
