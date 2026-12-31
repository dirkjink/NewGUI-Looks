# Redundant code in the look packages

As of 2026-12-30, commit `8969ac5`. This is an analysis with a proposal; nothing
of it has been implemented.

## Result

Yes, a central library is worth it. It helps most with the fuzz targets and the
test helpers, not with the drawing code.

| Area | Lines of code (1) | of these redundant (2) | Recommendation |
| --- | ---: | ---: | --- |
| Fuzz targets | 32,376 | 30,830 (95 %) | move out first, without risk to the appearance |
| Production code | 125,875 | 52,964 (42 %) | move out in part, an estimated 30 to 40 % of it |
| Test code | 86,322 | 16,006 (19 %) | move out the helper functions only (about 9,000) |

To these come about 21,000 lines of CMake that are nearly the same except for
names. Merging them, however, conflicts with the template cmake-canonical
([section 5](#5-build-files-and-tools)).

The recommendation is a new, statically linked package, here called
`liblookcommon`, and five steps that can be merged one by one
([section 6](#6-proposal)).

(1) Lines in functions and classes, without comments, blank lines, includes and
constants.

(2) Copies beyond the first one. The same means: the same text after the name of
the look has been replaced.

## 1. Starting point

- There are 62 look packages. 60 have a `ControlLook` class of their own, all 62
  a `WindowDecorator` of their own.
- All 60 derive directly from `ngui::look::ControlLook` and keep NewGUI's flat
  look in `base_`, to which they pass on labels and spacing. There is no common
  layer in between.
- Each package compiles its sources twice: for the library and for the plugin.

**A model in the repository:** `ctwm` and `fvwm` have no controls of their own.
They use `athenalook::create_athena_variant()` and bring only a palette and
window frames. That makes about 1,000 lines instead of 3,200 to 4,700, and shows
that dependencies between packages, installation included, work here.

## 2. Production code

The 52,964 redundant lines are distributed like this:

| Kind | Lines | Suitability |
| --- | ---: | --- |
| the same in at least 10 looks, without a dependency on the look | 12,360 | can be moved out directly |
| the same in at least 10 looks, but dependent on constants or types of the look | 11,846 | with parameters or hooks |
| the same in fewer than 10 looks | 17,743 | only in single cases, rather through families of looks |
| class declarations | 11,015 | shrinks only with a base class |

### 2.1 Free drawing and geometry functions

| Function | Looks | Variants | Note |
| --- | ---: | ---: | --- |
| `band_of`, `inset_sides` | 60 | 1 | literally the same |
| `has_area` | 62 | 2 | the second variant (ctwm, fvwm) is equivalent |
| `is_on`, `shows_focus`, `text_view_height` | 59–60 | 1 | literally the same |
| `page_side` | 56 | 1 | literally the same |
| `triangle_in` | 29 | 1 | literally the same |
| `hex()` | 62 | – | in every color header |
| `draw_lines` | 60 | 3 | the same task, solved in three ways (27/26/7) |
| `draw_pattern` (character pattern) | 22 | 1 | another function of this name in `gem` does something else |
| `draw_shadow` | 18 | 5 | 13 the same, see 2.4 |
| `over` | 32 | 2 | two ways to calculate, rounding may differ |
| `scaled` | 63 definitions | 5 | the font's reference size as a parameter |
| `draw_arrow` | 59 | 28 | do **not** unify: arrows are part of the appearance |

`struct Shade` (15 looks) and `struct Shadow` (16) are candidates too.

### 2.2 Window frames

| Method | Largest equal group (of 62) | Redundant lines |
| --- | ---: | ---: |
| `has_title_bar`, `has_border` | 62 | 488 |
| `region_at` | 42 | 892 |
| `is_enabled` | 34 | 703 |
| `resize_rect` | 25 | 378 |
| `footprint` | 17 | 641 |
| `resize_areas` | 15 | 995 |

Nearly all frames follow one of two patterns: resizing **outside** the window in
its shadow (15 looks, such as Breeze, Arc and Yaru) or **on** a visible frame. A
base class with the measures as parameters covers both. `draw`, `draw_title` and
`button_rect` stay in the look.

### 2.3 Controls

These methods are the same in nearly all 60 looks and could move to a base class
`ThemedControlLook`:

- `default_label_alignment`, `default_label_spacing`, `default_item_spacing`:
  only pass on to `base_` (60 of 60)
- `draw_scroll_bar_background` for two rectangles (60) and both
  `draw_slider_triangle` (58)
- `column_title_height` (60) and `list_row_text_inset` (57), with one measure as
  a parameter
- the four `draw_label`: 1,964 redundant lines. The course is the same, only
  `LabelStyle` differs; that would be a hook.

The header with the class declaration has about 300 lines per look, 18,536 in
all. It shrinks only by the methods that a look no longer overrides itself. So
most of the about 10,700 redundant lines there do **not** disappear.

### 2.4 Copies already drift apart

- **`draw_shadow`:** since the look Mint the function also takes the `spread`
  into account for the depth of the shadow. The older copies in Adwaita and
  Breeze do not. Adwaita uses `spread = 0` only, Breeze `spread = 1` for the
  active window. By calculation this should hardly be visible; it was not
  rendered.
- **`is_enabled`:** 14 looks hide the button to maximize in windows of a fixed
  size, 34 do not. In Waimea and Fluxbox this is documented and on purpose. In a
  base class it therefore has to be an explicit option.

## 3. Fuzz targets

The largest and simplest item:

| Part | Copies | Variants |
| --- | ---: | ---: |
| `call_method` (311 lines) | 60 | 4 |
| `FuzzInput` | 122 | 2 (one each for controls and frames) |
| `LLVMFuzzerTestOneInput` | 122 | 4 |
| `fuzz/regression_main.cpp` (86 lines) | 62 | 1 |

The variants of `call_method` differ, as far as compared, in the upper limit for
tick marks and in the name of one method they ask for. Both can be made a
parameter or merged. Only the look, the palette and the limit then stay in the
look.

The benefit goes beyond the lines: when `ControlLook` gets a new method, it has
to be added in 60 files today, or it is not fuzzed. The corpora stay valid as
long as the numbers of the methods stay the same.

## 4. Test helpers

| Helper | Copies | Largest equal group |
| --- | ---: | ---: |
| `drawn` (renders a look or a frame) | 116 | 29 (13 variants) |
| `is_near` | 135 | 60 |
| `OneGlyphText`, `SevenWideText` | 45 and 21 | all the same |
| `pixel`, `every_call`, `PrintTo` | 59–60 | all the same |
| `make_frame` | 62 | 28 |

The `TEST` cases themselves should stay where they are: 1,749 of 2,077 differ,
and they record the measured values of their look. About ten that every
look has are an exception, see [the steps](#steps).

## 5. Build files and tools

- 62 `CMakeLists.txt` with 14,652 lines in all; 98 % of the lines are in at least
  half of the packages. To these come `*-api-docs.cmake` (3,410),
  `tests/CMakeLists.txt` (2,418, all the same) and `*-config.cmake.in` (684).
- Technically a function such as `add_ngui_look(breeze ...)` would do. But it
  contradicts the aim that each package stands on its own and follows the
  template cmake-canonical. **That has to be decided in the template first.**
  Decided since, for this repository only: `add_look_package()` in
  `liblookcommon`, installed with it, so that each package still builds on its
  own ([CONVENTION.md](https://github.com/dirkjink/NewGUI-Looks/blob/main/CONVENTION.md)). All 62 looks use it, which
  saved about 10,100 lines of build files.
- Of the measuring tools, `mouse.py`, `frames.py` and `screen.py` are 28 files
  with only 6 different contents. The gain is small, and so is the effort.

## 6. Proposal

### Structure

```
liblookcommon/
  drawing      geometry, lines, patterns, shadows, colors (hex, over, Shade)
  frame        base class for window frames, measures as parameters
  controls     ThemedControlLook: passing on to base_, hook for LabelStyle
  testing      a target of its own: fuzz driver and test helpers, never linked into the product
```

- **Always static, with PIC and hidden symbols.** So each plugin stays a single
  file to load, and the common library needs no stable ABI.
- **Installed and exported.** Looks built statically need it for linking, so
  their `*-config.cmake.in` needs a `find_dependency`, as `ctwm` does it for
  Athena.
- **Marked as an internal package**, so that nobody outside the looks builds on
  it.

### Why not in NewGUI at once?

With `look/private/shared_parts.hpp` NewGUI already has a similar collection, but
it is private. A public API there ties both repositories to every change. The
other way round makes sense: try it here, and take over later what has proved
itself. Candidates are the fuzz driver (beside `ngui/test/look_calls.hpp`) and
default implementations, for example for `draw_slider_triangle`.

### Steps

All five steps are done: [liblookcommon](https://github.com/dirkjink/NewGUI-Looks/tree/main/liblookcommon)
holds the fuzz drivers, the `main()` that replays the corpora, the helpers of
the functional tests, the free drawing functions, and the base classes of the
window frames and of the controls. The unit tests keep their own, because they do without
GoogleTest and Skia. The figures on this page are those from before step 1.

In step 3 only functions moved that draw the same. The others stay in the looks:

- `over` is computed in two ways that round differently, which shows in a few
  pixels. The 17 looks with the first way share it, 15 keep the other one.
- `draw_lines` had three versions. Two of them, of 53 looks, draw the same from
  one pixel on; in a rectangle narrower than that one of them drew beyond it,
  which the shared one does not. The third one, of 7 looks, differs with
  translucent colors in rectangles less than two pixels wide and stays.
- `scaled`, `toned`, `is_light`, `shade` and `draw_arrow` depend on the measures
  of the look, or exist in too many versions.

Step 4 needed three classes instead of one, because six looks, such as Fusion,
resize on the frame and also outside it. Looks whose areas that resize are
arranged in another way, such as those with a bar below the content alone,
override them. Where the buttons are and what a frame draws stays in the look.

Step 5 needed one hook only, `label_style()`: the color of a label, how far it
is moved, and the color of the light copy below it. All 60 looks draw their
labels by it; before, there were more than 25 ways to do so. The measures of a
theme, such as the size of a check box, are data that the look hands to the base
class. What stays in the looks although it is the same in some of them:

- the drawing of buttons, tabs and sliders, because the functions it calls
  differ in every look;
- `menu_item_margins`, `text_control_insets` and `list_item_text_color`, which
  exist in three or four versions; one function for all would need switches.

This saved about 12,600 lines of code (by tokei, less the new class and its
tests), about twice the estimate: the headers shrink too, by every method that a
look no longer declares.

After the five steps, the test cases that check the same in every look followed:
that it registers once, that its plugin loads, that it draws nothing on odd
rectangles, that a tool button shows its icon, that its sizes follow the font,
and where its frame resizes. The checks are in `look_checks.hpp` and
`frame_checks.hpp`; each look keeps its `TEST` with the reason for it and passes
its measured values. This saved about 6,700 lines of code, less the checks and
their own tests. The other test cases, which differ in what they look at, stay in
the looks.

The marks along a slider followed: all 60 looks with controls of their own
computed their places in the same way, for a groove, a thumb or the edges of the
bar. `hash_marks.hpp` returns the places, and each look keeps its colors and
measures. This saved about 1,250 lines of code, tests included.

Then the arrows: `arrows.hpp` draws them as plain or rounded triangles, in steps
of whole pixels or from the pattern of a look. 57 looks use it, each with its
own measures. Arrows with a shape of their own, such as those of Bluecurve or
QtCurve, stay in their looks. This saved about 1,400 lines of code, tests
included.

The small functions that many looks had word for word came next. `colors.hpp`
now lightens, darkens and compares colors, and `drawing.hpp` places grooves,
marks and capsules, knows when a flat button shows its surface, and draws edges
and dashes. Six small functions that many looks overrode in the same way are now
the defaults of `ThemedControlLook`. Where a function differed in the last pixel
of a tiny rectangle or in the last bit of a color, the look keeps its own. This
saved about 1,950 lines of code, tests included.

| Step | Contents | Saving (lines of code) | Risk |
| --- | --- | ---: | --- |
| 1 | create the package, fuzz driver and `regression_main` | about 30,000 | low, no production code |
| 2 | test helpers | about 7,000–9,000 | low |
| 3 | free drawing functions | about 7,000–9,000 | low to medium, check pixels for `over` and `draw_lines` |
| 4 | base class for window frames | about 4,000–5,000 | medium |
| 5 | `ThemedControlLook` | about 4,000–7,000 | medium, many hooks make it hard to follow |

The savings of steps 2 to 5 are estimates from the groups above. Comments and
blank lines come on top.

**Safeguard:** from step 3 on, create the gallery images of all looks before and
after the change and compare them byte by byte. The tests alone are not enough,
because `is_near` lets deviations of 2 per color channel pass. It is best to
convert three different looks first, for example Breeze, Fluxbox and Windows
Classic, and then the rest.

### What should not be moved out

- Colors, measures, palettes, arrows, check marks and the drawing of the single
  controls. They make up the look; about 62,000 of the 125,875 lines of code
  occur in one look only.
- Methods that happen to be the same in a few looks. A common function with many
  switches would be worse than the copy.

### Possible later: families of looks

Some looks are so similar that the pattern of Athena could fit (share of common
lines in functions, measured against the smaller look):

- AgingGorilla and Esco: 61 %
- Fluxbox and Openbox: 61 %
- Raleigh and ThinIce: 56 %, Mist and ThinIce: 52 %
- Oroborus, Waimea, Esco and Sawfish: 48–54 %

This should be measured again only after step 5, because the base classes take up
a part of this similarity already.

## 7. Weighing up

**For it:** corrections take effect in all looks, a new version of NewGUI's
interface costs less, and clang-tidy checks less code. By Ninja's log the fuzz
targets make up about 15 % of the summed times of the steps in the preset `tidy`
and about 11 % in `ci`.

**Against it:** the looks are no longer independent of each other; a defect in
the library hits all of them. Besides, the collection counts as complete since
2026-12-30, so there will be no new looks for which copies could be saved.

**Conclusion:** steps 1 to 3 are worth it even for a complete collection. Steps 4
and 5 are worth it mainly if NewGUI goes on changing its look interface or the
looks are actively maintained.

## 8. Method and limits

- Examined were all versioned `.cpp` and `.hpp` files of the 62 packages, without
  `tools/`. Functions and classes were recognized by their formatting, stripped
  of comments and whitespace, and compared.
- Only functions with the same text count. Equivalent code written differently is
  missing, so in this respect the redundancy is rather underestimated.
- Whether a function depends on constants or types of the look was determined
  automatically by the names, and checked by hand in samples only.
- Nothing was rebuilt, compiled or rendered.
