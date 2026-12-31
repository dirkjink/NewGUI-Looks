# The COSMIC look

`libcosmiclook` draws NewGUI's controls and window frames as COSMIC, the desktop
of Pop!_OS, draws those of its programs, light and dark. Its ID is `cosmic`, its
display name "COSMIC". It needs only the core drawing profile (conformance level
C1), so it runs on every backend of NewGUI.

**Typical operating system:** Pop!_OS, since 24.04.

![NewGUI's gallery in the look COSMIC: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-cosmic-light.png)

The picture shows NewGUI's own font: pictures of the gallery are drawn without a
desktop, so there is no [font of its settings](#fonts) to take.

The values below were measured in Fedora 43 with COSMIC 1.11.0, from the
rendered pixels of a program with every control and of windows its compositor
framed. The code is written from these numbers. It contains no code, image or
icon of COSMIC, whose parts are under the MPL, the GPL and a Creative Commons
license.

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libcosmiclook_plugin`,
the file `ngui-look-cosmic.so` and the look `cosmic`.

## Surfaces {#surfaces}

Surfaces are flat, without gradients. Buttons have no border and are
translucent: on a card or a list their grays are blended with its color.

The accent marks the default button, everything that is on, the selected tab,
the text of selected rows, the focus, the symbols of the title bar and the edge
of the window with the focus. Text on the accent is light or dark, whichever has
more contrast. Where the accent itself is the color of a text and would be hard
to read, the theme replaces it, and so does the look: by black in the light
variant, by a paler tone in the dark one.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Window, text | `#D7D7D7`, `#121212` | `#1B1B1B`, `#E7E7E7` |
| Button | `#ACACAC` | `#3D3D3D` |
| Button under the mouse, pressed | `#929292`, `#929292` | `#393939`, `#262626` |
| Disabled button | `#C2C2C2` | `#2C2C2C` |
| Default button, text | `#00525A`, `#E1E1E1` | `#63D0DF`, `#030303` |
| Default button under the mouse, pressed, disabled | `#14555C`, `#5F888C`, `#6B9498` | `#63BAC6`, `#3C737A`, `#40767E` |
| Text field, border | `#D3D3D3`, `#B4B4B4` | `#1F1F1F`, `#3C3C3C` |
| Check box and radio button, border | `#D3D3D3`, `#161616` | `#1F1F1F`, `#BEBEBE` |
| Switch, off and on, thumb | `#636363`, the accent, `#BEBEBE` | `#808080`, the accent, `#161616` |
| Slider, right of the thumb | `#484848` | `#808080` |
| Progress bar, unfilled | `#9E9E9E` | `#636363` |
| List, card, menu | `#F5F5F5` | `#2E2E2E` |
| Text in them | `#272727` | `#C0C0C0` |
| Selected row of a list | `#DEDEDE` | `#4A4A4A` |
| Sidebar, selected row, under the mouse | `#EBEBEB`, `#D0D0D0`, `#C2C2C2` | `#272727`, `#343434`, `#3A3A3A` |
| Selected tab, tab under the mouse | `#C0C0C0`, `#B4B4B4` | `#2A2A2A`, `#313131` |
| Scroll bar, trough | `#828282`, `#CDCDCD` | `#656565`, `#242424` |
| Border of a menu | `#B4B4B4` | `#3C3C3C` |
| Dividers, edge of a window | `#B0B0B0` | `#444444` |
| Symbols of a title bar without the focus | `#7F7F7F` | `#6E6E6E` |
| Tool tip | `#BEBEBE` | `#161616` |
| Success, failure | `#00572C`, `#890418` | `#5EDB8C`, `#FFA09A` |

The accent is COSMIC's own, `#00525A` in the light and `#63D0DF` in the dark
variant, or any color the application or the system names.

## Sizes {#sizes}

In pixels at COSMIC's font size of 14 pixels. Sizes of controls follow the font
in use, rounded to whole pixels; lines, radii and bars do not.

| Part | Size |
| --- | --- |
| Button, drop-down | 32 high, round ends |
| Text field | 36 high, border 2, radius 8 |
| Check box, radio button | 16 |
| Switch | 48 × 24 |
| Slider | groove 4, thumb 20 × 18 |
| Progress bar | 4 |
| Bar of a tab view | 44, with a line of 1; below the selected tab 4 |
| Menu, card | radius 8; items of a menu 36 high |
| Scroll bar | 8 |
| Title bar | 48 high, buttons 32 round, 40 apart, all at the right |

The focus is a line of one pixel in the accent, two pixels away from the
control.

A window has a line of one pixel around its edge and round corners, also at the
bottom. With the focus a line of three pixels in the accent surrounds it: title
bars look the same with and without the focus but for their symbols. The shadow
is black, 5 pixels lower than the window: at 25 % and 21 wide with the focus, at
22 % and 23 wide without it, in the dark variant at 35 % and 28 %. It was fitted
to the measured pixels and stays within 2.5 % of them.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings, as the theme does: Open Sans and Noto Sans Mono in COSMIC. How a
program or the user switches this is described for
[the Adwaita look](adwaita-look.md#fonts). The label of the selected tab, column
titles, labels of groups and the title of a window are bold.

## Differences from the theme {#differences}

- **Selected menu item.** In the light variant COSMIC's item under the mouse
  is `#F6F6F6` on a menu of `#F5F5F5`, which cannot be seen. The look gives it
  the gray of the selected item of a drop-down.
- **Focus.** COSMIC does not show it on every control. The look draws the line
  around check boxes, radio buttons, switches, the thumb of a slider and
  drop-downs too, so that one can work without a mouse.
- **Text field with the focus.** COSMIC draws a ring outside the field.
  NewGUI's text fields have no room around them; the look colors the border.
- **Disabled buttons** have gray text; COSMIC leaves it as it is.
- **Mixed check boxes** show a bar.
- **Spinner.** The number and its two buttons lie in a text field.
- **Selected text** has a pale tone of the accent behind it.
- **Rows of lists** are at least 32 high; COSMIC's, with more room for the
  finger, 48.
- **Bars in a column of a list** have a pale tone of the accent, so that the
  text NewGUI writes over them can be read.
- **Scroll bar.** It lies in a lane of 12. With nothing to scroll there is no
  trough.
- **Drop-downs** have a triangle instead of COSMIC's icon.
- **Progress bar** and switch change without a movement, as in every look.

## Measuring again {#measuring}

`libcosmiclook/tools/measure/` holds what the values were measured with: a
container with a fixed version of Fedora, a program that uses a fixed commit of
COSMIC's toolkit to show every control in every state, and a script that lets
COSMIC's compositor frame a window, both without a screen. They write colors and
pictures:

```sh
docker build --build-arg UID="$(id -u)" -t cosmic-measure libcosmiclook/tools/measure
libcosmiclook/tools/measure/run.sh build/measure     # *.txt, *.png
```

For a newer toolkit, change `rev` in `Cargo.toml`, renew `Cargo.lock` with
`cargo update -p libcosmic` and compare the text files.
