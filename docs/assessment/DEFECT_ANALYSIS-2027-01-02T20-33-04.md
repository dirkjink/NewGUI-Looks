# Code & Defect Analysis: NewGUI-Looks / libjugendstillook

1. Identification of the codebase
   - **Repository:** `https://github.com/dirkjink/NewGUI-Looks.git`
   - **Commit (full object ID, SHA-1 object format):** `1559d1a550e0b41b38089b031c494d611ef9a7ef`; submodule `./external/NewGUI` at `1bdf4a55cd0ee484f8315f2a2a3da404ebebe6dd`
   - **Reference (branch/tag):** `refs/heads/main`
   - **Working tree:** clean (only ignored files: `./build/`, `./docs/project/`, `./.github/scripts/__pycache__/`)
2. Scope of the analysis
   - **Included:** `./libjugendstillook/libjugendstillook/`, `./libjugendstillook/CMakeLists.txt`, `./libjugendstillook/tools/`
   - **Followed where a path led there:** `./external/NewGUI/libngui/libngui/`, `./liblookcommon/liblookcommon/`
   - **Excluded:** all other looks, NewGUI and liblookcommon as subjects of their own, third-party packages
   - **Test-scope variant:** (b), because none was supplied. `./libjugendstillook/tests/` was consulted as coverage evidence only; test quality was not assessed
3. Analysis environment & tools
   - **Target environment:** GCC 13.3.0 (Ubuntu 13.3.0-6ubuntu2~24.04.2) with its libstdc++, `-std=c++23`, x86_64 Linux, glibc 2.39
   - **Build system:** CMake 4.5.1, Ninja 1.11.1, vcpkg (existing installed packages, nothing was installed)
   - **Analyzed build configuration:** preset `ci`: Release, static, `-O3 -DNDEBUG -fvisibility=hidden -fvisibility-inlines-hidden -Werror`, exceptions and RTTI on, no sanitizers, no `-ffast-math`, no library hardening. Flags from `./build/jugendstil-ci/compile_commands.json`
   - **Execution:** go-ahead given; builds, probes and fuzzing ran in a copy outside the workdir
   - **Analysis tools run:** ASan + UBSan without vptr (GCC 13.3, Debug); libFuzzer with ASan + UBSan (Clang 20.1.2); own probe program in static Release, shared Release and ASan builds. Existing CTest logs were read
4. Placement & Output
   - **Working directory (workdir):** `/home/dirk/IdeaProjects/NewGUI-Looks`
   - **Report output path:** `./docs/assessment/DEFECT_ANALYSIS-2027-01-02T20-33-04.md`
   - **Scope root (relative to the workdir):** `./libjugendstillook/`
   - **Path convention for finding locations:** `./<path relative to the workdir>:<line>`
   - **Evidence archive (outside the workdir):** `DEFECT_ANALYSIS-2027-01-02T20-33-04.evidence.tar.gz`, SHA-256 `28db50c181e3773bfe1a0f3574c8803c1f4a3da987b817f539d3b6290ea78099`

## 1. Executive summary

The look draws and measures soundly on the paths examined. The defects found are all in the tree component (`create_tree()`, `create_tree_item()`, `frame_tree()`) and in the plugin's font choice. The most serious one: after an application takes the list out of a framed tree and destroys it, the frame goes on using the freed list during layout, drawing and button clicks. ASan confirms all three. It should be fixed first. Second comes the item factory: in an ordinary `OutlineListView` its labels are drawn with the baseline at the top edge of the row. Both paths can be reached through the documented public API, and no test for either was found within the searched scope. Two Low findings and two open questions follow.

Targets: every file scored 4 or 5 was read in full, every failure scenario has a result, and the only High finding is confirmed by execution. Whether an independent second pass would find nothing further cannot be shown. The blind reading found one Medium defect that the first reading had missed, so more Medium or Low defects in the tree component are plausible.

**Test verdict (variant b; test quality not assessed).** Search scope for all rows: `./libjugendstillook/tests/`, `./libjugendstillook/libjugendstillook/*.test.cpp` and `*.fuzz.cpp`.

| Risk path | Covering test and asserted result |
|---|---|
| Removing the list from a framed tree | No test found within the searched scope (`remove_self`, `remove_child`) |
| `create_tree_item()` in an ordinary list | No test found within the searched scope (`create_tree_item` with `OutlineListView`); the "plain" list in `./libjugendstillook/tests/tree/driver.cpp:204` holds a `StringItem` |
| Toggling a branch | `SupportsMultipleSelectionAndBranchInvocation`: row count 3 → 1 → 3 for adjacent levels; none found for skipped levels (`.level =`) |
| Shift + wheel | No test found within the searched scope (`wheel`) |
| Scroll range of the framed tree | `FitsTheScrollBarsToTheVisibleTree`: the widest label is reachable |
| Row reflow and hit testing | `ReflowsDetailsWhenResized`: heights, `index_of()`, selection |
| Invalid rectangles | `HandlesOddRectangles` (canvas discards nothing) and the control-look fuzz target |
| Plugin loading | `LoadsIntoARegistry`: ID, name and version; drawing through the plugin is not asserted |

## 2. Scope & methodology

- **Method:** static reading of the scope, then a blind reading of five files by an independent reader without my suspicions, then execution, then an attempt at refutation by a second independent reader. My candidates for the sample were recorded before I saw the blind reading (`own-candidates.md` in the archive).
- **Review depth:** all hand-written `.cpp` files and public headers in full; `private/jugendstil_control_look.hpp` targeted; the two generated tables skimmed, with a complete check of verbs against coordinate counts (812 shapes / 15,634 values and 266 / 5,744, all matching).
- **Stack:** C++23 static or shared library plus a `dlopen` plugin. The look has no threads of its own; windows may draw from several threads, and shared state is limited to function-local static objects, whose initialization is thread-safe. Errors use `std::expected` and `std::optional`. No persistence or messaging.
- **Existing analysis:**
  - Warnings as errors: configured and executed in the `ci` build.
  - ASan/UBSan: configured as a preset; an existing local log shows 104 of 104 tests passed.
  - CI: the Build and CodeQL workflows succeeded for `6f9420f0c4dce4e05778d565397e7c2542d59ece`, the parent merged by HEAD. CodeQL for HEAD was still running when queried.
  - Fuzzing: two targets in the nightly workflow; neither covers the tree component or the font adapter.
- **Run for this report:**
  - `libjugendstillook.jugendstil_control_look.fuzz`: 55 s, 179,762 runs, no finding.
  - `libjugendstillook.jugendstil_window_decorator.fuzz`: 55 s, 78,251 runs, no finding.
  - Probe program `defect-probe`; each finding names its subcommand.
- **Deviations of the probe builds:** `LIBNGUI_WITH_TEXT=ON`, which the `ci` preset leaves off, so that real fonts are used. The ASan build is Debug.
- **Not run or not verified:** the probes work on views without a window; what happens inside a window is a static argument where noted. TSan, MSan and clang-tidy were not run. Windows, macOS, Blend2D and GPU backends were not examined. The package's tests were not rerun.
- **Operational material:** no tickets, crash dumps or production logs were supplied. They could have shown whether applications actually replace the list in a framed tree.
- **Snapshot:** the tree was clean, so the commit and submodule IDs identify the analyzed state.
- **Severity:** High = memory or lifetime defect on a rare but reachable path; Medium = visibly wrong result on a documented use, or a coverage gap at a risky spot; Low = minor effect or unusual input. **Confidence:** high = executed or complete from source; medium = depends on a stated assumption.

## 3. Statistics

| Finding type | Critical | High | Medium | Low | Total |
|---|---:|---:|---:|---:|---:|
| Runtime defect | 0 | 1 | 1 | 1 | 3 |
| Coverage gap | 0 | 0 | 1 | 0 | 1 |
| Convention deviation | 0 | 0 | 0 | 1 | 1 |
| **Total** | **0** | **1** | **2** | **2** | **5** |

- **Evidence status:** E1: 4, E2: 0, E3: 1
- **Open questions:** 2
- **Struck candidates:** 7
- **Systemic patterns:** 0
- **Blind-reading sample** (confirmed Medium+ runtime defects): own reading n₁ = 1, blind reading n₂ = 2, both m = 1. With m < 7 no total is estimated.

**Struck candidates**

1. Horizontal range too small in ordinary outline lists: NewGUI starts every row at the visible left edge (`./external/NewGUI/libngui/libngui/widgets/list_view.cpp:120`), so horizontal scrolling there reveals nothing in any look. Not caused by this look.
2. Crash after unloading the plugin: windows take looks only from the default registry, which has no removal. With a separate registry, releasing the display list after both looks were gone succeeded, also in the shared build, where the plugin really was unmapped.
3. `create_tree()` fills slowly: one range computation at 16,000 rows took 185 µs, against 240 µs for NewGUI's own list.
4. Stale hover index after scrolling: never used for access, and no documented expectation is violated.
5. Width of custom items: NewGUI's own computation adds the item width to the indentation in the same way.
6. Removing the frame's scroll bars or buttons: the contract calls taking out a widget's own parts a programming error (`./external/NewGUI/libngui/libngui/view.hpp:346`).
7. Preferred size 0 × 0 of an empty tree: differs from the header of `OutlineListView`, but no harmful consumer was found.

## 4. Ranking

Change history does not separate the files: one commit (`5da1946de43b91c35fbf2df6a65221bf88856c81`) introduced all of them, and there are no bug fixes yet. Paths are relative to `./libjugendstillook/libjugendstillook/`.

| File | Score | Rationale | Review depth |
|---|---:|---|---|
| `jugendstil_tree.cpp` | 5 | Overrides of drawing, sizing and input; hierarchy pointers | full |
| `jugendstil_tree_frame.cpp` | 5 | Non-owning child pointers, messages, layout | full |
| `jugendstil_fonts.cpp` | 4 | Text system adapter, process-wide state, plugin boundary | full |
| `jugendstil_tree_drawing.cpp` | 4 | Geometry shared by drawing and hit testing | full |
| `jugendstil_poppies.cpp` | 4 | Static display lists, plugin boundary, window buttons | full |
| `jugendstil_control_look.cpp` | 3 | Many drawing branches | full |
| `jugendstil_control_look_containers.cpp`, `_lists.cpp` | 3 | Rectangle arithmetic | full |
| `jugendstil_window_decorator.cpp` | 3 | Hit testing and title layout | full |
| `jugendstil_tree_scroll.cpp`, `jugendstil_ornaments.cpp` | 3 | Repetition loops, scaling | full |
| `jugendstil_drawing.cpp`, `jugendstil_palette.cpp`, `jugendstil_tree_art.cpp` | 2 | Helpers, contrast, table access | full |
| `jugendstil_look.hpp`, `jugendstil_tree.hpp`, `jugendstil_look_plugin.cpp` | 2 | Public contracts, plugin entry | full |
| `private/jugendstil_control_look.hpp` | 1 | Declarations | targeted (override declarations) |
| Other private headers (colors, drawing, fonts, tree drawing, decorator) | 1 | Declarations and constants | full |
| `private/jugendstil_klatschmohn.hpp`, `private/jugendstil_tree_art.hpp` | 1 | Generated data | skimmed, counts checked |
| `../tools/` | 1 | Import scripts, not part of the build | skimmed |

| # | Failure scenario | Source of the expectation | Result |
|---:|---|---|---|
| 1 | An application changes a framed tree and the process corrupts memory | `./external/NewGUI/libngui/libngui/view.hpp:343` | Finding 1 |
| 2 | Items from the public factory are unreadable in a list they are documented for | `./libjugendstillook/libjugendstillook/jugendstil_tree.hpp:62` | Finding 2 |
| 3 | A branch cannot be opened with the keyboard | `./docs/looks/jugendstil-look.md:195` | Finding 4; Right and Left still work |
| 4 | A click near a flower button closes the window by mistake | `./docs/looks/jugendstil-look.md`, window buttons | No defect found; circular hit test read in full, fuzz run clean, `HitTestsOnlyTheFlowerCircles` asserts it |
| 5 | Resizing to tiny or invalid sizes crashes or hangs drawing | `./external/NewGUI/libngui/libngui/gfx/canvas.hpp` | Prevented by `has_area()` guards, e.g. `./libjugendstillook/libjugendstillook/jugendstil_control_look_containers.cpp:65`; fuzz run clean |
| 6 | Changing or unloading the look crashes the application | `./external/NewGUI/libngui/libngui/look/look_registry.hpp:184` | Not reproduced; struck candidate 2 |
| 7 | The user's system font is ignored | `./external/NewGUI/libngui/libngui/application.hpp:60` | Finding 5, static plugin only; the shared build is correct |
| 8 | Large trees make the interface stall | No source for a limit | No disadvantage against NewGUI's list; struck candidate 3 |

## 5. Findings

### 🔴 Critical

None.

### 🟠 High

- [ ] 1. [./libjugendstillook/libjugendstillook/jugendstil_tree_frame.cpp:283] {High} {Confidence: high} {Runtime defect} {lifetime & memory}
  - The frame uses a destroyed list → `TreeFrame` keeps a raw pointer to the list and never learns that the list has left the frame.
    - Violated contract/invariant: a widget that was given a child for a role goes on without it once it is taken out, and learns of this in `invalidate_layout()` (./external/NewGUI/libngui/libngui/view.hpp:343, invariant at ./external/NewGUI/libngui/libngui/view.cpp:246). The list is documented as available under its original name (./libjugendstillook/libjugendstillook/jugendstil_tree.hpp:71)
    - Feasible path: `frame_tree(create_tree("archive"), …)` → `find_view("archive")->remove_self()` → result destroyed → next layout (./libjugendstillook/libjugendstillook/jugendstil_tree_frame.cpp:238), drawing (:258) or clear button (:271) accesses freed memory; the home button (:274) does the same by reading
    - Triggering condition & premises: only when the application takes out and destroys the list while the frame lives on; user input alone does not cause it. The contract names other widgets as examples; applying its general wording to `TreeFrame` is an inference
    - Evidence status: E1. ASan build, `defect-probe uaf`, `uaf-draw`, `uaf-message`: each reports `heap-use-after-free`, called from lines 203/238, 258 and 271. Control `uaf-control`: NewGUI's `ScrollView` survives the same sequence. In Release the layout call returned without a visible crash
    - Impact: undefined behavior; crash or memory corruption
  - Fix strategy: let the frame notice the child's removal the way NewGUI's own containers do, and have layout, drawing and buttons work without a list. Cover removal with a test under ASan.
  - Note: the independent refuter confirmed the defect but would rate it Medium because of the unusual trigger. High follows the severity scale used here.

### 🟡 Medium

- [ ] 2. [./libjugendstillook/libjugendstillook/jugendstil_tree.cpp:121] {Medium} {Confidence: high} {Runtime defect} {correctness}
  - Labels sit above their rows → under Jugendstil, `Entry::update()` sets width and height but skips `StringItem::update()`, the only place that sets the text baseline.
    - Violated contract/invariant: the factory returns "An item for OutlineListView::add_item() or add_list()" (./libjugendstillook/libjugendstillook/jugendstil_tree.hpp:62); `StringItem` draws at the baseline its `update()` measured (./external/NewGUI/libngui/libngui/widgets/string_item.cpp:80 and :117)
    - Feasible path: `OutlineListView::add_item(create_tree_item(…))` → `Entry::update()` (./libjugendstillook/libjugendstillook/jugendstil_tree.cpp:121) → `OutlineListView::draw_item()` (./external/NewGUI/libngui/libngui/widgets/outline_list_view.cpp:803) → `StringItem::draw_item()` with baseline 0
    - Triggering condition & premises: always, when Jugendstil is the current look and the list was not made by `create_tree()`. If the item was measured under another look first, it keeps that look's baseline
    - Evidence status: E1. Static Release build, `defect-probe baseline`: first row 0–26, baseline at 0.0; a plain `StringItem` has its baseline at 15.0 in a row of 21. `defect-probe switched`: baseline stays at 15.0 while the row grows from 21 to 26
    - Impact: wrong result; the first label is mostly cut off, each later one overlaps the row above. Detail and flower are not drawn there either
  - Fix strategy: keep the base class's measurements valid whenever the item is drawn by an ordinary list, or restrict the documented use to lists from `create_tree()`.

- [ ] 3. [./libjugendstillook/libjugendstillook/jugendstil_tree_frame.cpp:208] {Medium} {Confidence: high} {Coverage gap} {test quality}
  - The lifetime and mixed-use paths of the tree component have no check that would have shown findings 1, 2 and 4.
    - Risk path: removal of the list (./libjugendstillook/libjugendstillook/jugendstil_tree_frame.cpp:283), items in ordinary lists (./libjugendstillook/libjugendstillook/jugendstil_tree.cpp:121), skipped levels (:556), wheel handling (:499)
    - Search scope: `./libjugendstillook/tests/` and `*.test.cpp`, `*.fuzz.cpp` in the package; patterns `remove_self|remove_child`, `OutlineListView`, `.level =`, `wheel`, `glyph_outline|slant|emoji`
    - Result: no test found within the searched scope
    - Evidence status: E3, from the searches above
    - Impact: concealed defect
  - Fix strategy: add tests for these paths and let the sanitizer job run them; consider a fuzz target that edits, resizes and draws a framed tree.

### 🟢 Low

- [ ] 4. [./libjugendstillook/libjugendstillook/jugendstil_tree.cpp:556] {Low} {Confidence: high} {Runtime defect} {correctness}
  - Enter and double-click do nothing on some folders → toggling counts only children exactly one level deeper, while drawing counts the nearest deeper item as a child.
    - Violated contract/invariant: "Double-click and Enter toggle a branch" (./docs/looks/jugendstil-look.md:195); sparse levels are expected (./libjugendstillook/libjugendstillook/jugendstil_tree.cpp:160)
    - Feasible path: items at levels 0 and 2 → `branches()` draws a folder (:161) → Enter → `invoke()` (:550) → count is 0 → base `invoke()` fails without a message
    - Triggering condition & premises: no descendant exactly one level below, single selection, no invocation message. `TreeEntry::level` is documented as "one more for each child", so such input through the factory departs from its wording; other items are not bound by it
    - Evidence status: E1. `defect-probe sparse`: child level 1 gives rows 2 → 1; child level 2 gives rows 2 → 2 and an error result
    - Impact: wrong result; the latch and the arrow keys still work
  - Fix strategy: use one definition of "has children" for drawing and toggling.

- [ ] 5. [./libjugendstillook/libjugendstillook/jugendstil_fonts.cpp:200] {Low} {Confidence: high} {Convention deviation} {robustness}
  - A plugin with its own static NewGUI ignores the application's choice of system fonts → the look asks a process-wide setting, of which such a plugin has a separate copy.
    - Rule: a plugin must draw only through the `DrawContext` it is given, because the toolkit's global objects are other ones in the plugin (./external/NewGUI/libngui/libngui/look/extension/look_plugin.hpp, comment before `LIBNGUI_LOOK_PLUGIN`)
    - Deviation: `Application::system_fonts()` for labels (:200) and window titles (:240, by reading)
    - Evidence status: E1. `defect-probe fonts` with system fonts on: static plugin draws "Federo", the linked library and the plugin in the shared build draw "Liberation Sans", the font the host's text system assigned (the probe ran without a desktop font)
    - Impact: wrong typeface. Not a defect in the documented setup: ./README.md:185 requires a shared NewGUI for plugins, but gives only missing icons as the reason
  - Fix strategy: add fonts to the documented limits of static plugins, or derive the decision from the host's text system.

### ❔ Open questions

- [ ] 6. [./libjugendstillook/libjugendstillook/jugendstil_tree.cpp:509] {Potential severity: Low} {Confidence: medium} {Open question} {correctness}
  - At either end of the horizontal range, Shift + wheel scrolls the list vertically instead. `defect-probe wheel`: horizontal 586 of 586, vertical 0 → 78; inside a window the toolkit uses a whole page per notch (by reading).
    - Missing premise: whether this is intended. The explicit range check suggests so; ./docs/looks/jugendstil-look.md:199 says without qualification that Shift and the wheel scroll horizontally
    - Missing evidence: a decision by the maintainers (open business question)
    - Potential impact if confirmed: surprising jump in the list; nothing is lost
  - Fix strategy: state the intended behavior in the documentation or stop at the end of the range.

- [ ] 7. [./libjugendstillook/libjugendstillook/jugendstil_tree.cpp:254] {Potential severity: Low} {Confidence: medium} {Open question} {correctness}
  - Color emoji may vanish from the slanted detail text. The fallback to normal text only handles a missing outline, but the toolkit returns an empty one for "Noto Color Emoji" (`defect-probe emoji`).
    - Missing premise: that the emoji would be visible in normal text. In the Skia build used here it was not: `defect-probe emoji3` counts 0 pixels for it as label and as detail, against 60 and 39 for the letter "P"
    - Missing evidence: the same probe with a backend and font that do draw color glyphs
    - Potential impact if confirmed: single glyphs missing from secondary text; the accessible name still contains them
  - Fix strategy: if confirmed, tell glyphs without an outline from true spaces and use the normal text path for the former.

## 6. Systemic patterns

None. The raw child pointer of finding 1 was checked as a class: `TreeFrame` is the only view in the scope that keeps pointers to children (query: `grep -nE "^  [A-Za-z:]+\* [a-z_]+_;" *.cpp private/*.hpp`, 5 hits, all in `jugendstil_tree_frame.cpp:283-287`; four of them are the frame's own parts).
