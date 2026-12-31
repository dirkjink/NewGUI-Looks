# The elementary look

`libelementarylook` draws NewGUI's controls and window frames as the stylesheet
of elementary OS draws those of its programs, light and dark. Its ID is
`elementary`, its display name "elementary". It needs only the core drawing
profile (conformance level C1), so it runs on every backend of NewGUI.

**Typical operating system:** elementary OS.

![NewGUI's gallery in the look elementary: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-elementary-light.png)

The picture shows NewGUI's own font: pictures of the gallery are drawn without a
desktop, so there is no [font of its settings](#fonts) to take.

The values below were measured in Fedora 43 with elementary's stylesheet 8.2.2,
GTK 4.20.4 and Granite 7.8.1, from the rendered pixels of GTK's widgets. The
code is written from these numbers. It contains no code, image or icon of the
stylesheet or of Granite, which are under the GPL and the LGPL.

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libelementarylook_plugin`,
the file `ngui-look-elementary.so` and the look `elementary`.

## Surfaces {#surfaces}

Buttons, menus and the title bar have a lighter first row and, mostly in the
dark variant, a gradient from top to bottom. What depends on the accent is
computed from it, so that it follows any accent:

| Part | Color |
| --- | --- |
| Ring of the focus | the accent at 30 % |
| Default button, flat button with the focus, selected text | a pale tone of the accent; a deep one in the dark variant |
| Text of the default button | a dark tone of the accent; a pale one in the dark variant |
| Border of a mark that is on, of a filled bar | the accent darkened to 80 %; gray in the dark variant |
| Link | the accent darkened to 76 %; the accent in the dark variant |

For the default accent, links have the two measured colors below.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Window, text | `#FAFAFA`, `#333333` | `#333333`, `#FFFFFF` |
| Text field, border | `#FFFFFF`, `#C8C8C8` | `#3A3A3A`, `#242424` |
| Disabled text field, border | `#F3F3F3`, `#C2C2C2` | `#2F2F2F`, `#212121` |
| Button, first row, border | `#FAFAFA`, `#FCFCFC`, `#C8C8C8` | `#474747` to `#414141`, `#525252`, `#242424` |
| Button pressed or on, border | `#EEEEEE`, `#BEBEBE` | `#2B2B2B`, `#1E1E1E` |
| Disabled button, border | `#F7F7F7`, `#DEDEDE` | `#323232`, `#2B2B2B` |
| Default button, border, text | `#DAEBFA` to `#D1E6F9`, `#A4CBED`, `#2D577B` | `#38648E` to `#32608A`, `#242424`, `#D8ECFE` |
| Selected row of a list | `#E0E0E0` | `#575757` |
| Column title, text, line | the window's color, `#5B5B5B`, `#CCCCCC` | a button's, `#DADADA`, `#292929` |
| Menu, selected item | `#FAFAFA`, `#DCDCDC` | `#333333`, `#515151` |
| Border of menus, groups and pages | `#C8C8C8` | `#0D0D0D` |
| Bar of a tab view, tab under the mouse | `#F3F3F3`, `#E6E6E6` | `#2C2C2C`, `#2E2E2E` |
| Trough of a scroll bar | `#D2D2D2` | `#5C5C5C` |
| Title bar | `#E5E5E5` to `#DFDFDF` | `#323232` to `#2C2C2C` |
| Title bar without the focus, its symbols | `#EAEAEA`, `#8E8E8E` | `#393939`, `#9C9C9C` |
| Tool tip | `#303030` | `#1C1C1C` |
| Link | `#2684D6` | `#5FABF4` |
| Success, failure | `#3A9104`, `#C6262E` | `#9BDB4D`, `#ED5353` |

The accent is elementary's blueberry, `#58AEF9` in the light and `#50A3F3` in
the dark variant, or any color the application or the system names. Selected
rows are gray with any accent, and so is the filled part of a slider.

## Sizes {#sizes}

In pixels at 9 pt (12 pixels). Sizes of controls follow the font in use, rounded
to whole pixels; lines, radii and bars do not.

| Part | Size |
| --- | --- |
| Corners of buttons and fields | radius 3 |
| Button | 25 high |
| Drop-down | 27 high |
| Text field | 37 high |
| Check box, radio button | 15; both with a check mark |
| Switch | 52 × 27 |
| Slider | groove 6, thumb 17; no thumb while disabled |
| Progress bar | 9 |
| Bar of a tab view | 28; the selected tab is a box in it |
| Menu | radius 6, items 27 high, selection from side to side |
| Column title | 24 |
| Scroll bar | 14 with a trough of 8; thumb 4, under the mouse 10 |
| Title bar | 24 high, buttons 24 square: close at the left, maximize at the right |

The focus is a ring of two pixels around a control. In the light variant the
control's border takes the accent too.

A window has a line of black at 20 %, dark at 75 %, around its edge, and round
corners of 6, also at the bottom. Its shadow consists of two, black at 60 %, 16
wide, 5 smaller and 10 lower than the window, and at 24 %, 7 wide; without the
focus one at 48 %, 6 wide. The dark variant has stronger ones. They were fitted
to the measured pixels and stay within 4 % of them.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings, as the theme does: Inter in elementary OS. How a program or the user
switches this is described for [the Adwaita look](adwaita-look.md#fonts). Column
titles and the title of a window are bold.

## Differences from the theme {#differences}

- **Minimize.** elementary's windows have no such button. The look draws one
  beside maximize for windows that can be minimized; a program leaves it out
  with the window's flags.
- **Pressed title buttons** become paler; the theme shows no difference.
- **Line of light below controls.** The theme draws a faint light or dark line
  under controls and symbols of the title bar. NewGUI's controls have no room
  below them; the look leaves it out.
- **Ring of text fields and drop-downs** lies inside their border, for the same
  reason.
- **Text of a button with the focus** keeps its color; the theme gives it a tone
  of the accent.
- **Field with an error** has a red border; the theme only colors its text.
- **Spinner** is as high as a text field; the theme's is 26 high.
- **Open title of a menu bar** is marked with the gray of a selected item; the
  theme marks nothing.
- **Group.** The label lies inside the frame, 4 pixels from it.
- **Scroll bar.** With nothing to scroll there is no trough: the theme hides the
  bar, NewGUI leaves its place empty.
- **Progress bar** is drawn without the moving shine.
- **Animations.** Changes of state are immediate, as in every look.

## Measuring again {#measuring}

`libelementarylook/tools/measure/` holds what the values were measured with: a
container with a fixed version of Fedora, in which a fixed commit of the
stylesheet is built, and a program that shows every control in every state and
the frame of a window, without a screen. It writes sizes, colors and pictures:

```sh
docker build --build-arg UID="$(id -u)" -t elementary-measure libelementarylook/tools/measure
libelementarylook/tools/measure/run.sh build/measure     # *.txt, *.png
```

For a newer stylesheet, change `STYLESHEET` in the `Dockerfile` and compare the
text files.
