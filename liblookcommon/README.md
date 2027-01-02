# liblookcommon

What the look packages of this repository share. It is internal to them: its API
may change with every version, and nothing outside the looks should build on it.

It holds what the looks draw with and what their tests have in common:

| CMake target | What it is |
| --- | --- |
| `lookcommon::lookcommon` | what the looks draw with: parts of rectangles and controls, lines, dots, dashes, triangles and patterns (`drawing.hpp`), arrows (`arrows.hpp`), the marks along a slider (`hash_marks.hpp`), colors, their shades and contrast (`colors.hpp`), soft shadows (`shadow.hpp`); and the base classes of their controls (`themed_control_look.hpp`) and window frames (`window_frame.hpp`) |
| `lookcommon::testing` | the drivers `ControlLookFuzzer` and `fuzz_window_decorator()`, which turn a fuzz target's input into calls of a look and check what it leaves |
| `lookcommon::test_helpers` | what the functional tests share: drawing controls and window frames into images, comparing colors, writing parts of an image as text, text systems with made-up fonts; and checks of what every look has to do (`look_checks.hpp`, `frame_checks.hpp`), which a test calls with the measured values of its look |
| `lookcommon::fuzz_main` | the `main()` that replays a corpus in every test run, in place of libFuzzer |

All are static libraries. `lookcommon::lookcommon` goes into every look and
every plugin, with hidden symbols, so that a plugin stays a single file; a look
built statically needs the installed package for linking. The other three are for
tests only, and no look links them.
`lookcommon::test_helpers` exists only with a NewGUI that has its test kit and
Skia.

**Building a look package:** the package also brings two CMake functions, in the
workspace and installed
([liblookcommon-look-package.cmake](cmake/liblookcommon-look-package.cmake)).
`add_look_package()` creates a look's library, plugin, unit tests, fuzz targets,
API reference and installation from its name and its files; `add_look_tests()`
builds its functional tests.

**Only linking a look:** two options leave out what an application does not need.

| Option | Default | Off |
| --- | --- | --- |
| `LIBLOOKCOMMON_BUILD_TEST_LIBRARIES` | `ON` | only `lookcommon::lookcommon` is built, and NewGUI needs no test kit |
| `LIB<LOOK>LOOK_BUILD_PLUGIN` | `ON` | the look is built as a library only |

**What stays in a look:** its colors, measures, arrows and check marks, and
functions that only have the name in common. Some looks keep an `over()`, a
`draw_lines()` or a `draw_dotted()` of their own, because the shared one rounds
otherwise or draws other pixels.

**Controls:** a look's control look derives from `ThemedControlLook`. It gives the
measures of its theme as `ControlMeasures`, says with `label_style()` what color a
label has, and draws the controls. The base class turns the measures into sizes,
draws the labels, and answers what nearly all themes decide the same way. A
theme that decides otherwise overrides that method; there are no switches for
it.

**Window frames:** a look's decorator derives from one of three classes and gives
its measures, where the buttons are, and what everything looks like.

| Class | Resizes | Looks |
| --- | --- | --- |
| `WindowFrame` | on a visible frame | 39, such as Fluxbox, Motif and Windows Classic |
| `ShadowFrame` | in the shadow around the window | 18, such as Breeze, Jugendstil and Yaru |
| `ThinFrame` | on the frame, and outside it where that is a mere line | 6, such as Fusion and Plastik |

**What stays in a look's tests:** what makes up the look, such as its palette,
the measured colors and patterns, the size of a button, and a tolerance other
than the usual 2 of 255 with the reason for it.

**Changing the drivers:** the numbers of the methods and the order in which the
arguments are read are the format of the corpora in `lib*look/fuzz/corpus/`. A
new method gets a new number; the existing ones stay.

Why the package exists: [Redundant code in the look packages](../docs/look-redundancy.md).
