# The look Greybird

`libgreybirdlook` draws NewGUI's controls as the theme Greybird draws those of
GTK 3, and its window frames as Xfwm draws them with that theme: the look of the
Xfce desktop in Xubuntu, light and dark. Its ID is `greybird`, its display name
"Greybird". It needs only the core drawing profile (conformance level C1), so it
runs on every backend of NewGUI.

**Typical operating system:** Xubuntu.

![NewGUI's gallery in the look Greybird: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-greybird-light.png)

The values below were measured in Fedora 43 with Greybird 3.23.4 and Xfwm
4.20.0, from the rendered pixels of GTK's widgets and of Xfwm's window frame.
The code is written from these numbers. It contains no code, image or icon of
Greybird or of Xfwm, which are under the GPL.

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libgreybirdlook_plugin`,
the file `ngui-look-greybird.so` and the look `greybird`.

## Surfaces {#surfaces}

Nearly every surface has a gradient from top to bottom and, while a control can
be used, a lighter first row. Check boxes, switches and sliders have a shadow of
one row below them.

What is blue in the theme is a tone of one color: its lightness and its
saturation multiplied by a number each. The look computes these tones from the
accent, so that they follow any accent. For the theme's own blue they differ
from the measured pixels by at most 4 of 255:

| Part | Tone of the accent, light variant |
| --- | --- |
| Default button, its border under the mouse | 107 % to 99 %, 56 % |
| Selected item of a menu, its border | 119 % to 101 %, 80 % |
| Open title of a menu bar, its border | 120 % to 100 %, 110 % |
| Progress bar, its border | 110 % to 90 %, 70 % |
| Filled part of a slider, its border | 107 % to 93 %, 70 % |
| Link | 80 %; 178 % in the dark variant |

Text on the accent is white, and dark on a pale accent, on which white could not
be read.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Window, text | `#CECECE`, `#3C3C3C` | `#3B3E3F`, `#EEEEEC` |
| Border of controls and groups | `#828282` | `#1D1F1F` |
| Text field | `#FCFCFC` | `#2D2E30` |
| Disabled text field, text | `#E0E0E0`, `#858585` | `#353839`, `#959696` |
| Button, border at the side | `#DCDCDC` to `#CCCCCC`, `#949494` | `#36393A` to `#2D2E30`, `#2B2C2D` |
| Button under the mouse | `#ECECEC` to `#DCDCDC` | `#3C4041` to `#313434` |
| Button pressed or on | `#B8B8B8` to `#AAAAAA` | `#252727` to `#2F3132` |
| List, text, row under the mouse | `#FCFCFC`, `#212121`, `#F3F3F3` | `#2D2E30`, `#FFFFFF`, `#363739` |
| Sidebar, selected row | `#DAE0E6`, `#D0D8DF` | `#222222`, `#212121` |
| Column title | `#9C9C9C` | `#8E8E8E` |
| Menu | `#FCFCFC` | `#303133` |
| Page of a tab view, its border | `#D9D9D9`, `#BABABA` | `#3E4142`, `#353738` |
| Trough of a progress bar | `#B3B3B3` | `#313334` |
| Trough of a scroll bar, across | `#E9E9E9` to `#FEFEFE` | `#565A5B` to `#888D8F` |
| Thumb of a scroll bar, under the mouse | `#D6D6D6`, `#C6C6C6` | `#424647`, `#343637` |
| Title bar, first row | `#E3E3E3` to `#CECECE`, `#FFFFFF` | `#3B3E3F`, `#414343` |
| Title, without the focus | `#686868`, `#BBBBBB` | `#FFFFFF`, `#BBBBBB` |
| Line around the window | `#939393` | `#1D1F1F` |
| Tool tip | `#292929` | `#0C0C0D` |
| Link | `#2D71B8` | `#6FA4DC` |
| Success, failure | `#4E9A06`, `#CC0000` | `#4E9A06`, `#CC0000` |

The accent is Greybird's blue, `#398EE7` in the light and `#145BA6` in the dark
variant, or any color the application or the system names.

## Sizes {#sizes}

In pixels at 10 pt (13.3 pixels). Sizes of controls follow the font in use,
rounded to whole pixels; lines, radii and bars do not.

| Part | Size |
| --- | --- |
| Corners of buttons, fields and tabs | radius 3 |
| Button, drop-down | 28 high |
| Text field | 30 high |
| Check box, radio button | 16 |
| Switch | 42 × 22 |
| Slider | groove 5, thumb 15 |
| Progress bar | 10 |
| Bar of a tab view | 29; tabs 4 apart, the selected one open to its page |
| Menu | square corners, items 27 high, selection from side to side |
| Column title | 25 |
| Scroll bar | 16, thumb 9 |
| Title bar | 23 high, the middles of its buttons 22 apart, the last 14 from the edge |

The focus is a dashed line, two pixels on and one off, in the text's color at
30 %: inside a button, around a check box. A text field has a border in the
accent instead.

A window has a line around its edge and round corners at the top. Its shadow is
black at 31 %, 13 wide, 6 lower than the window, wider than it by 4.5 at the
sides and less high by 8; it is the same without the focus. It was fitted to the
measured pixels and stays within 1 % of them.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings, as the theme does; it was measured with Noto Sans of 10 pt. How a
program or the user switches this is described for
[the Adwaita look](adwaita-look.md#fonts). Column titles and the title of a
window are bold.

## Differences from the theme {#differences}

- **Text of tabs.** The titles of tabs that are not selected have the usual text
  color; the theme shows them in gray.
- **Focus of a switch** is a plain ring on its thumb, not a dashed one.
- **Focus of a slider** is a border of its thumb in a tone of the accent, not a
  dashed line around the whole slider, for which NewGUI has no room.
- **Pressed title buttons** have the accent in both variants. The dark theme
  shows a teal there that occurs nowhere else in it.
- **Symbols of the title bar** have one color each; the theme's upper row is a
  little darker than the lower one.
- **Pressed button of a spinner.** The theme's looks like one at rest; the look
  makes it darker, in the dark variant paler, so that a click shows.
- **Success in the dark variant** has the light variant's green. The theme's,
  `#356904`, can hardly be read on its window.
- **Radio items of a menu** have the box of a check mark: NewGUI does not tell
  the look which of the two an item is.
- **Border of a menu.** The theme's is black at 20 %, dark at 73 %, over what
  lies behind the menu; the look's lies over the menu's own color.
- **Selected row of a sidebar** has one color; the theme's has a gradient within
  its first pixels.
- **Tool bars** have the window's color; the theme gives them a gradient of
  their own, but NewGUI has no color for them.
- **Scroll bar.** With nothing to scroll there is no trough: the theme hides the
  bar, NewGUI leaves its place empty.
- **Animations.** Changes of state are immediate, as in every look.

## Measuring again {#measuring}

`libgreybirdlook/tools/measure/` holds what the values were measured with: a
container with a fixed version of Fedora and two programs that show every
control in every state and the frame of a window, without a screen. They write
sizes, colors and pictures:

```sh
docker build --build-arg UID="$(id -u)" -t greybird-measure libgreybirdlook/tools/measure
libgreybirdlook/tools/measure/run.sh build/measure     # *.txt, *.png
```

For a newer Greybird, change the version of Fedora in the `Dockerfile` and
compare the text files.
