# The Breeze look

`libbreezelook` draws NewGUI's controls and window frames as KDE Plasma draws
those of its applications, light and dark. Its ID is `breeze`, its display name
"Breeze". It needs only the core drawing profile (conformance level C1), so it
runs on every backend of NewGUI.

**Typical operating system:** KDE neon, Kubuntu and other Linux distributions
with KDE Plasma.

![NewGUI's gallery in the look Breeze: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-breeze-light.png)

The picture shows NewGUI's own font: pictures of the gallery are drawn without a
desktop, so there is no [font of its settings](#fonts) to take.

The values below were measured in Fedora 43 with Breeze 6.7.6 and Qt 6.10.3,
from the rendered pixels of Qt's widgets and of KWin's window decoration. The
code is written from these numbers. It contains no code, image or icon of
Breeze, which is under the GPL.

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libbreezelook_plugin`,
the file `ngui-look-breeze.so` and the look `breeze`.

## Surfaces {#surfaces}

Most surfaces and lines are the text color or the accent at a low opacity over
what lies below. The look computes them from the palette in the same way, so
that they follow any accent:

| Part | Color |
| --- | --- |
| Border of buttons, fields, groups, menus and tables, separators | the text color at 20 % |
| Button that is on | the text color at 12.5 % |
| Groove of sliders and progress bars | the text color at 14 %, line at 20 % |
| Filled part of a groove | the accent at 70 %, line at 20 % |
| Arrows | the text color at 85 % |
| Border under the mouse and with the focus | the accent |
| Pressed button, mark that is on, selected menu item, row under the mouse | the accent at 30 % |
| Default button, title of a column and tab under the mouse | the accent at 20 % |
| Border of the default button, of a row under the mouse, of a selected menu item | the accent at 50 % and 80 %; the accent with 15 % of the text color |
| Tab that is not selected | black at 17 % over the window |
| Line of shadow below a button | black at 12.5 % |
| Thumb of a scroll bar, under the mouse | the text color at 30 %, the accent at 50 % |

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Window, text | `#EFF0F1`, `#232629` | `#202326`, `#FCFCFC` |
| Button | `#FCFCFC` | `#292C30` |
| Lists, documents and text fields | `#FFFFFF` | `#141618` |
| Group, page of a tab, menu | `#F4F5F5` | `#1C1F22` |
| Text on a selection | `#FFFFFF` | `#FCFCFC` |
| Title bar active, inactive | `#DEE0E2`, `#EFF0F1` | `#292C30`, `#202326` |
| Tool tip | `#F7F7F7` | `#292C30` |
| Link, visited | `#2980B9`, `#9B59B6` | `#1D99F3`, `#9B59B6` |
| Error, success | `#DA4453`, `#27AE60` | `#DA4453`, `#27AE60` |
| Disabled button, border, text | `#F0F0F0`, `#E2E2E2`, `#A8A9AA` | `#272A2E`, `#35383B`, `#6D6F72` |

The accent is Breeze's blue `#3DAEE9`, or any color the application or the
system names. Selected rows, selected text and the open title of a menu bar are
the accent itself.

## Sizes {#sizes}

In pixels at the theme's font of 10 pt (13.33 pixels). Sizes of controls follow
the font in use, rounded to whole pixels; lines, radii and bars do not.

| Part | Size |
| --- | --- |
| Corners of buttons, fields, groups, menus, selections and windows | radius 5 |
| Button | 34 high: the frame 32, a row above it, the shadow's line below |
| Drop-down, text field | 32 high |
| Check box, radio button | 16; the check box has radius 4.5 |
| Slider | groove 6, thumb 18 |
| Progress bar | 6 |
| Tab | 30, line of the selected tab 3 |
| Menu | items 29 high, selection 4 in from the sides |
| Column title | 30 |
| Scroll bar | thumb 8, line towards the content 1 |
| Arrow | 9 wide, 4.5 high, line 1 |
| Title bar | 28 high, buttons 18 wide, 24 apart: minimize, maximize, close |

The focus is the blue border of a control. Check boxes and radio buttons, whose
border is blue when they are on, have a line below their label instead.

A window has no line at its edge. Its shadow is black at 82 %, 42 wide and 10
lower than the window; without the focus black at 54 %.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings, as the theme does: Noto Sans in a Plasma left as it is. How a program
or the user switches this is described for
[the Adwaita look](adwaita-look.md#fonts). No label is bold.

## Differences from the theme {#differences}

- **Spinner.** Its buttons stand side by side and show minus and plus; the theme
  has two arrows, one above the other. NewGUI can put stacked buttons only
  beside the field, not in its frame.
- **Title of a group** at the left instead of in the middle.
- **Scroll bar** 16 wide instead of 21: NewGUI takes the width from the content
  of lists with columns. In a sidebar it has the color of lists, not that of the
  window.
- **Lists and scroll views** have square corners: NewGUI does not cut their
  content to a round frame.
- **Selected text** in text fields keeps its color in the light variant; the
  theme makes it white.
- **Tree lines** between the rows of an outline are left out.
- **Switch.** Qt's widgets have none; this one is made of the parts of the
  slider.
- **Shadow of a menu.** The window manager draws it in Plasma, it was not
  measured; NewGUI's is a usual one.
- **Title bar** without the menu of the application and the button for all
  desktops, which NewGUI does not have.
- **Animations.** Changes of state are immediate, as in every look.

## Measuring again {#measuring}

`libbreezelook/tools/measure/` holds what the values were measured with: a
container with a fixed version of Fedora and two programs that show every
control in every state and the frame of a window, without a screen. They write
sizes, colors and pictures:

```sh
docker build --build-arg UID="$(id -u)" -t kde-measure libbreezelook/tools/measure
libbreezelook/tools/measure/run.sh build/measure     # light.txt, dark.txt, *.png
```

It measures [the look Oxygen](oxygen-look.md#measuring) too. For a newer Breeze,
change the version of Fedora in the `Dockerfile` and compare the text files.
