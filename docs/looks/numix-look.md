# The look Numix

`libnumixlook` draws NewGUI's controls as the theme Numix draws those of GTK 3,
and its window frames as the window manager Marco draws them with that theme:
flat and gray with a red accent, light or dark, with dark title bars and menus
in both variants. Numix belongs to no desktop; many distributions offer it. Its
ID is `numix`, its display name "Numix". It needs only the core drawing profile
(conformance level C1), so it runs on every backend of NewGUI.

**Typical operating system:** Antergos (discontinued), in the variant Numix
Frost; otherwise a theme to install on any Linux.

![NewGUI's gallery in the look Numix: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-numix-light.png)

The values below were measured in Ubuntu 24.04 with Numix 2.6.7 (the theme
`Numix` and its dark variant), GTK 3.24.41 and Marco 1.26.2, from the rendered
pixels of GTK's widgets and of Marco's window frame. The code is written from
these numbers. It contains no code, image or icon of Numix or of Marco, which
are under the GPL.

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libnumixlook_plugin`, the
file `ngui-look-numix.so` and the look `numix`.

## Surfaces {#surfaces}

Every surface has one color. Buttons are gray, also when they are on or pressed:
the light variant makes them darker then, with white text. The accent marks what
is chosen: check boxes, switches, the filled part of a slider, the line below
the selected tab, and selections. A button with the focus looks like one under
the mouse.

Text and signs on the accent change to white or dark where the theme's color
could not be read on an accent the user chose.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Window, text | `#DEDEDE`, `#555555` | `#444444`, `#DDDDDD` |
| Button, border | `#F0F0F0`, `#B2B2B2` | `#525252`, `#404040` |
| Button under the mouse or with the focus, border | `#F6F6F6`, `#9B9B9B` | `#626262`, `#454545` |
| Button pressed, or on and under the mouse, border | `#A7A7A7`, `#9B9B9B` | `#353535`, `#252525` |
| Button on, border | `#B2B2B2`, `#B2B2B2` | `#393939`, `#2C2C2C` |
| Button disabled, border, text | `#D3D3D3`, `#B2B2B2`, `#9A9A9A` | `#484848`, `#383838`, `#909090` |
| Text field, border, with the focus | `#FFFFFF`, `#B2B2B2`, `#8E8E8E` | `#333333`, `#363636`, `#2D2D2D` |
| Text field disabled, and the shade inside its border | `#E6E6E6` | `#2E2E2E` |
| Text field invalid, border | `#F98E86`, `#E21B0C` | `#A73C35`, `#E21B0C` |
| Empty check box, disabled, its sign | `#FFFFFF`, `#AAAAAA`, `#CACACA` | `#363636`, `#3D3D3D`, `#8B8B8B` |
| Switch that is off, border | `#E8E8E8`, `#DADADA` | `#404040`, `#3B3B3B` |
| Groove of a slider | `#B2B2B2` | `#373737` |
| Thumb of a slider, border | `#FFFFFF`, `#9B9B9B` | `#525252`, `#292929` |
| Progress bar, border | `#F4F4F4`, `#D3D3D3` | `#4B4B4B`, `#404040` |
| List, sidebar and page of a tab view, text | `#FFFFFF`, `#333333` | `#333333`, `#EEEEEE` |
| Border of lists and groups, separator | `#BDBDBD`, `#C8C8C8` | `#3C3C3C`, `#3D3D3D` |
| Column title, line beside and below | `#AAAAAA`, `#DEDEDE` | `#888888`, `#444444` |
| Bar of a tab view, its lines | `#E6E6E6`, `#CCCCCC` | `#2E2E2E`, `#292929` |
| Tab selected, under the mouse | `#F6F6F6`, `#EDEDED` | `#3D3D3D`, `#2F2F2F` |
| Scroll bar, thumb, under the mouse | `#D1D1D1`, `#6F6F6F`, `#434343` | `#3A3A3A`, `#222222`, `#141414` |
| Success, failure | `#2E7D32`, `#F44336` | `#4CAF50`, `#F44336` |

The same in both variants:

| Part | Color |
| --- | --- |
| Title bar, line around the window, menu bar, menu | `#444444` |
| Title, without the focus; also the signs of its buttons | `#DDDDDD`, `#AAAAAA` |
| Text of menus, open title of a menu bar | `#EEEEEE`, `#686868` |
| Tool tip, border, text | `#444444`, `#363636`, `#EEEEEE` |
| Ring of a switch that is off | `#8E969E` |

The accent is Numix's red, `#F0544C` in both variants, or any color the
application or the system names. These are tones of it, by their lightness: a
link has 109 %, the border of a switch that is on 94 %, the thumb of a scroll
bar the mouse holds 92 %, in the dark variant 117 %, and a title button the
mouse holds 79 %.

## Sizes {#sizes}

In pixels at 10 pt (13.3 pixels). Sizes of controls follow the font in use,
rounded to whole pixels; lines, radii and bars do not.

| Part | Size |
| --- | --- |
| Corners of buttons, fields and switches | radius 2 |
| Button, drop-down, text field | 31 high |
| Check box, radio button | 16 |
| Switch | 66 × 24, thumb 30 × 18 |
| Slider | groove 3, thumb 17 |
| Progress bar | 8 with its border |
| Bar of a tab view | 34 with its lines, the accent 2 |
| Menu | square corners, items 27 high, selection from side to side |
| Column title | 26 |
| Scroll bar | 10 with the line at its side, thumb 7 |
| Title bar | 27 with the line around the window, the middles of its buttons 27 apart |

The focus is a dashed line, two pixels on and one off, in the accent at 50 %,
around a check box and around the thumb of a switch. Buttons and text fields
change their colors instead.

A window has slightly round corners at the top. Its shadow is black at 17 %, 14
wide and 6 wider than the window, without the focus at 19 %, 13 wide and 4
wider; it lies evenly on all sides. A menu has a line of black around it, at
13 %, in the dark variant at 60 %, and a shadow of black at 20 %, 3 wide and a
pixel lower. The shadows were fitted to the measured pixels.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings, as the theme does; it was measured with Noto Sans of 10 pt. How a
program or the user switches this is described for
[the Adwaita look](adwaita-look.md#fonts). Column titles and the title of a
window are bold.

## Differences from the theme {#differences}

- **Drop-downs in the light variant** are dark, those of the dark variant.
  NewGUI writes their text in the color of the menu's items, and Numix's menus
  are dark: the light text could not be read on a light button.
- **Default button** has the accent, lighter under the mouse and darker while it
  is pressed. The theme does not mark it. It has a color for the action it
  suggests, a green that does not follow the accent.
- **Text of tabs.** The titles of tabs that are not selected have the usual text
  color; the theme shows them paler.
- **Disabled switch in the dark variant** is dark. The theme shows the one of
  the light variant, which is brighter than one that can be used.
- **Links** are a tone of the accent; the theme's, `#FC6F5D`, is a little more
  orange.
- **Text of an invalid field** keeps its color; the theme's turns white.
- **Success in the light variant** is a darker green. The theme's, `#4CAF50`, can
  hardly be read on its window.
- **List with the focus** has a border in the accent.
- **Title buttons.** Minimize is a pixel farther from the others than in the theme.
- **Radio items of a menu** have a check mark: NewGUI does not tell the look
  which of the two an item is.
- **Scroll bar.** With nothing to scroll there is no trough: the theme hides the
  bar, NewGUI leaves its place empty.
- **Animations.** Changes of state are immediate, as in every look.

## Measuring again {#measuring}

The look was measured with the tool for themes of GTK 3 that
[the look Menta](menta-look.md#measuring) describes. For Numix:

```sh
docker build --build-arg UID="$(id -u)" -t gtk3-measure libmentalook/tools/gtk3
libmentalook/tools/gtk3/run.sh build/measure Numix=Adwaita Numix:dark=Adwaita
```
