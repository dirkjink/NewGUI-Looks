# The Yaru look

`libyarulook` draws NewGUI's controls and window frames as Ubuntu's theme Yaru
draws those of GTK 4 applications, light and dark. Its ID is `yaru`, its
display name "Yaru". It needs only the core drawing profile (conformance level
C1), so it runs on every backend of NewGUI.

**Typical operating system:** Ubuntu, since 18.10.

![NewGUI's gallery in the look Yaru: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-yaru-light.png)

The values below were measured on Ubuntu 24.04 with the theme's own settings:
from the computed style of GTK 4 widgets and from their rendered pixels. The
code is written from these numbers. It contains no style sheet, image or icon
of Yaru, which is under the GPL-3.0-or-later (its icons under CC-BY-SA).

## Looking at it {#gallery}

NewGUI's gallery shows every control. It is built outside this workspace, with
the same compiler as the plugin. Both use NewGUI as a shared library, or the
[icons of buttons are missing](#plugin-icons):

```sh
# the plugin, in a directory of its own: the loader tries every library there
cmake --preset shared -B build/shared-release -DCMAKE_BUILD_TYPE=Release
cmake --build build/shared-release --target libyarulook_plugin
mkdir -p build/plugins build/shots
cp build/shared-release/libyarulook/ngui-look-yaru.so build/plugins/

# the gallery
cmake -S external/NewGUI -B build/gallery -G Ninja \
  --toolchain "$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" \
  -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=ON -DBUILD_TESTING=OFF \
  -DNEWGUI_BUILD_GALLERY=ON -DLIBNGUI_WITH_SKIA=ON -DLIBNGUI_WITH_SVG=ON \
  -DLIBNGUI_WITH_TEXT=ON -DLIBNGUI_WITH_SDL3=ON \
  -DNGUI_GALLERY_ICON_DIR="$PWD/external/NewGUI/libngui/data/icons/haiku/svg"
cmake --build build/gallery --target ngui_gallery

# the window
NGUI_LOOK_PATH=build/plugins NGUI_CONTROL_LOOK=yaru NGUI_WINDOW_FRAMES=look \
  build/gallery/ngui_gallery/ngui-gallery
# or pictures: gallery-yaru-light.png and gallery-yaru-dark.png
NGUI_LOOK_PATH=build/plugins \
  build/gallery/ngui_gallery/ngui-gallery --snapshot build/shots --scale 2 --look yaru
```

### Icons and the plugin {#plugin-icons}

A plugin that links NewGUI statically has a copy of NewGUI of its own, and with
it an empty `gfx::ImageRegistry`. NewGUI's looks ask that registry for the size
of a control's icon, get none and draw nothing: buttons in tool bars are empty.
Icons that NewGUI's widgets draw themselves, as in lists, are not affected.
This holds for every look plugin that draws icons through NewGUI's looks; the
fix belongs in NewGUI. Until then:

- the plugin and the application use the same shared `libngui`, as above, or
- the application links `yarulook::yarulook` and calls `register_yaru_look()`.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Window, text | `#FAFAFA`, `#3D3D3D` | `#2C2C2C`, `#F7F7F7` |
| Lists and text fields, text | `#FFFFFF`, black | `#272727`, white |
| Border | `#CCCCCC` | `#131313` |
| Disabled surface, text | `#FCFCFC`, `#9C9C9C` | `#2A2A2A`, `#929292` |
| Button: at rest, under the mouse, pressed | `#FFFFFF`, `#FAFAFA`, `#DBDBDB` | `#3C3C3C`, `#414141`, `#1B1B1B` |
| Default button, border | `#11A428`, `#073F0F` | `#0E7F1F`, `#021104` |
| Trough of sliders and progress bars, tab header | `#E3E3E3` | `#202020` |
| Menu, selected item | `#FAFAFA`, `#EBEBEB` | `#1D1D1D`, `#3C3C3C` |
| Title bar active, inactive | `#EBEBEB`, `#FAFAFA` | `#222222`, `#2C2C2C` |
| Warning, error, success | `#F99B11`, `#C7162B`, `#109B26` | the same |

The accent is Ubuntu's orange `#E95420`. The theme derives its tones by moving
the accent's lightness (HSL) by a fixed amount; the look does the same with any
accent the application or the system names:

| Tone | Light | Dark |
| --- | --- | --- |
| Marks and switches | `#EB6637` | `#E95420` |
| Marks under the mouse | `#EE7F58` | `#EC6D40` |
| Marks pressed | `#E84D17` | `#D14515` |
| Focus ring, at 70 % | `#EF8661` | `#EF8661` |
| Links | `#AC3911` | `#F08762` |

The default button stays green with every accent, as in Yaru.

## Sizes {#sizes}

In pixels at the theme's font of 11 pt (14.67 pixels). Sizes of controls follow
the font in use, rounded to whole pixels; lines, radii and bars do not.

| Part | Size |
| --- | --- |
| Button, drop-down, text field | 34 high, radius 6, border 1 |
| Focus ring | 2 wide, inside the control's edge; around check boxes and slider thumbs |
| Check box, radio button | 16; the check box has radius 3 |
| Switch | 50 x 26, knob 2 from the edge |
| Slider | bar 4, thumb 20 |
| Progress bar | 4 |
| Tab header | 37, line of the selected tab 3 |
| Group frame, menu, window (top) | radius 12 |
| Menu item | 30 high, selection 6 in from the sides, radius 6 |
| Scroll bar | 14, thumb 8; over the content 3 until the mouse is on it |
| Title bar | 37, buttons 22 wide, 34 apart: minimize, maximize, close |

## Differences from the theme {#differences}

- **Font.** The desktop's Ubuntu Sans is not among the fonts NewGUI brings; the
  look keeps NewGUI's font.
- **Animations.** Changes of state are immediate, as in every look: NewGUI gives
  a look the state only.
- **Group label.** It is bold, as in every look of NewGUI; GTK's own frames have
  it in the regular weight.
