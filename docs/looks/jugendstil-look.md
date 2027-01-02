# The look Jugendstil

Jugendstil is an original Art Nouveau design for NewGUI. A pair of poppies
frames the window title, with leaves following a gold line out to the sides.
The same flower marks a chosen radio button and the movable part of a slider.
[Federant and Federo](#fonts) distinguish headings from everyday controls.
The look's ID is `jugendstil` and the package is `libjugendstillook`.

![NewGUI Gallery with the ivory Jugendstil palette, a green title bar with a dragonfly and poppies, and an inspector with floral controls](../images/gallery-jugendstil-light.png)

![NewGUI Gallery with the dark green Jugendstil palette, light lettering, mint selections and gold details](../images/gallery-jugendstil-dark.png)

## Trying the look {#gallery}

The look needs NewGUI's C2 drawing profile. Both Skia and Blend2D can draw it.
The plugin and application should use the same shared build of NewGUI, as
described in [the gallery build instructions](yaru-look.md#gallery). To build
just this plugin in the workspace and run that gallery on Linux, use the
following commands.

```sh
cmake --preset shared -B build/jugendstil -DCMAKE_BUILD_TYPE=Release \
  -DNEWGUI_LOOKS=jugendstil
cmake --build build/jugendstil --target libjugendstillook_plugin
mkdir -p build/jugendstil/plugins
cp build/jugendstil/libjugendstillook/ngui-look-jugendstil.so build/jugendstil/plugins/
NGUI_LOOK_PATH="$PWD/build/jugendstil/plugins" NGUI_CONTROL_LOOK=jugendstil \
  NGUI_WINDOW_FRAMES=look build/gallery/ngui_gallery/ngui-gallery
```

The same environment settings work with other NewGUI applications. The last
one asks NewGUI to draw the window frame. A native system frame leaves the
look's controls and palette in place.

## Using the library

An application can register the look directly. Link the installed package in
CMake and register it once before choosing the look.

```cmake
find_package(libjugendstillook 0.1 CONFIG REQUIRED)
target_link_libraries(app PRIVATE jugendstillook::jugendstillook)
```

```cpp
#include <libjugendstillook/jugendstil_look.hpp>

std::expected<void, ngui::Error> use_jugendstil() {
  auto& registry = ngui::look::LookRegistry::get_default();
  auto added = jugendstillook::register_jugendstil_look(registry);
  if (!added) {
    return added;
  }
  return registry.set_current(jugendstillook::jugendstil_look_id);
}
```

## Federant and Federo {#fonts}

![The Blütenatelier demo with Federant headings and German labels and editable text in Federo](../images/jugendstil-federant.png)

The plugin draws window titles in
[Federant Regular](https://github.com/google/fonts/tree/main/ofl/federant)
at 1.5 times the application's plain text size. It uses
[Federo Regular](https://github.com/google/fonts/tree/main/ofl/federo)
for control labels at the application's chosen size. Both typefaces are by
Cyreal. The library and plugin each include both fonts and work offline.
The text system supplies missing glyphs. A host without support for loading
fonts keeps its own fonts.

NewGUI draws some text directly. Version 29 of its look interface only
resolves font roles from NewGUI's built-in families. The gallery above uses
the library's `with_jugendstil_fonts` adapter to apply the two fonts to
that text as well. Layout, drawing and caret positions use the same face.

| NewGUI role | Typeface | Examples |
| --- | --- | --- |
| Plain | Federo Regular | Buttons, menus, list entries and text fields |
| Bold | Federant Regular | Group labels, column headings and emphasized text |
| Fixed | Application's monospaced font | Code and fixed-width text |

To use it, link `jugendstillook::jugendstillook` and `ngui::text`, and wrap
the application's text system once at startup, before creating any windows.

```cpp
#include <libjugendstillook/jugendstil_look.hpp>
#include <libngui/text/font_source.hpp>
#include <libngui/text/font_text_system.hpp>
#include <libngui/text/text_system.hpp>
#include <utility>

// In the application's entry point
auto fonts = ngui::text::FontTextSystem::create(ngui::text::system_font_source());
if (!fonts) {
  return 1;
}
auto styled = jugendstillook::with_jugendstil_fonts(std::move(*fonts));
ngui::text::TextSystem::set_default(styled.get());
// Create the application and run it here.
ngui::text::TextSystem::set_default(nullptr);
```

Keep `styled` alive until all windows have closed. The adapter follows the
current look. It preserves explicit view fonts and the application's choice
of text size. Selecting a different look restores its own typography.
Setting `NGUI_SYSTEM_FONTS=on` gives the system font priority. A plugin that
links NewGUI statically cannot see this setting and keeps drawing labels and
window titles in its own fonts; use the same shared build, as described above.

The package installs separate SIL Open Font License 1.1 notices for
[Federant](https://github.com/google/fonts/blob/main/ofl/federant/OFL.txt)
and [Federo](https://github.com/google/fonts/blob/main/ofl/federo/OFL.txt).

## Drawing and layout {#controls}

The floral buttons, switch medallions, leaf sprays and dragonfly are drawn
with NewGUI paths and basic shapes. They need no image files, SVG renderer
or external theme directory. A flower at icon size has a solid center.
Larger flowers have separate stamens. Long stems absorb the extra width of
a window while the ornaments keep their proportions.

The table gives sizes in logical pixels with a plain font of 12 pixels.
Control heights and the space for button ornaments grow with the text.

| Part | Size | Behavior |
| --- | --- | --- |
| Push button | 34 high | Each end has 31 pixels for a poppy and leaves. Small and flat tool buttons give that space back to the label or icon. A pop-up button keeps its arrow at the right. |
| Text and menu fields | 31 high | A double edge shows keyboard focus. Invalid input keeps a red edge and a tinted field, with an inner focus line while editing. |
| Check box and radio button | 18 across | A check, a dash and an empty box distinguish the three check states. A radio button has a flower when selected. |
| Switch | 50 by 25, plus room for focus | The thumb changes position. A check or a small ring marks the free end. |
| Slider | 22 by 22 thumb | The flower marks the value. The filled part starts at the left or bottom. |
| Progress bar | Up to 16 high | The vine is clipped to the completed part. The flower disappears when it would run past an end. |
| Scroll bars | 17 across | A vine repeats between the arrows. The 15-pixel grip carries an iris on vertical bars and a poppy on horizontal bars. When the list fits, only the muted vine and arrows remain. |
| Tabs | 31 high | Centered tabs have curved shoulders meeting the page on any of its four sides. The selected tab takes the selection colors. |

The title bar is at least 44 pixels high. A narrow window drops the dragonfly
and then the scrollwork to make room for the title and the three window
actions.

### Window actions {#window-actions}

![The poppy stem at the right of the title bar with a flower in profile, an open flower and a bud](../images/jugendstil-window-poppies.png)

The three flowers on the same stem come from `Klatschmohn.svg`. Each has a
circular mouse target. A ring appears behind the flower under the pointer.

| Flower from left to right | Action | Target diameter in logical pixels |
| --- | --- | --- |
| Half-open flower in profile | Minimize | 26 |
| Open poppy | Maximize or restore | 28 |
| Hanging bud | Close | 24 |

The space outside the circles remains part of the title bar. Pressing a
flower and moving outside its circle before releasing cancels the action.
A disabled flower stays in place in muted colors. A window with all three
actions disabled gives the whole space back to the title. Inactive windows
have quieter colors and a lighter shadow.

## Tree view {#tree}

![The Blütenarchiv with open folders, branching gold lines, a selected red poppy and two flowering scroll bars](../images/jugendstil-tree-light.png)

The [dark version](../images/jugendstil-tree-dark.png) uses ivory text on
pine green. A mint selection keeps the branches and flowers visible.

Loading the plugin gives existing NewGUI outline lists round expanders,
folders and a gold edge around the selection. The look receives one row
at a time. For connecting branches and counts of immediate children, use
the library's `create_tree()`. It returns an `OutlineListView`, so the
application can keep its selection messages, keyboard navigation and
accessibility code. When the application changes looks, the list follows
the new look.

```cpp
#include <libjugendstillook/jugendstil_tree.hpp>
#include <utility>

auto tree = jugendstillook::create_tree("archive");
tree->add_item(jugendstillook::create_tree_item({.label = "Wiesenblumen"}));
tree->add_item(jugendstillook::create_tree_item({
    .label = "Klatschmohn", .level = 1, .detail = "Papaver rhoeas",
    .flower = jugendstillook::TreeFlower::poppy}));
tree->select(1);
auto archive = jugendstillook::frame_tree(std::move(tree), "Blütenarchiv");
```

Add `archive` to a window layout. For a compact sidebar, add the unframed
tree to a `ScrollView` instead. Set an item's `expanded` field to `false` to
start a branch closed. A custom icon on a leaf takes precedence over its
botanical motif. The example uses a plain font size of 17 logical pixels.
This gives 36-pixel rows with Federo labels at 22, secondary text at 16
and a Federant heading at 26. Application-specified view fonts keep their
own size. In a narrow window the secondary text moves below the label.
The row and its clickable area grow together.

Click the round expander to open or close a branch. Right and Left move
between children and parents. Double-click and Enter toggle a branch
when the application has no invocation message. Collapsing a branch
containing the selected item moves the single selection to the parent,
as in other NewGUI outlines. Escape and the upper right button clear the
selection. Shift and the mouse wheel scroll horizontally while the rows are
wider than the view. The flower in the lower right returns both scroll bars
to the origin.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Panel | `#F9F1DC` | `#193631` |
| Page and field | `#FFFBEE` | `#102623` |
| Text | `#123830` | `#FFF6DC` |
| Selection | `#114C3E` | `#90D5B3` |
| Keyboard focus | `#00766B` | `#FFCA65` |
| Invalid input | `#B02616` | `#FF9078` |

`jugendstil_palette(dark, accent)` uses an optional accent for selections,
marks, links and progress. Translucent accents are composited over the
default green. When an accent is too close to the panel color, the look
adjusts it towards the text color. This keeps both the selection and the
filled part of a progress bar distinct from their backgrounds. The lettering
on the selection has a contrast ratio of at least 4.5 to 1.
The poppies, brass and gold remain the same across accent changes.
