# The look Materia

`libmaterialook` draws NewGUI's controls as the theme Materia draws those of
GTK 3, and its window frames as the window manager Marco draws them with that
theme: after Google's Material Design, light or dark. Materia belongs to no
desktop; many distributions offer it. Its ID is `materia`, its display name
"Materia". It needs only the core drawing profile (conformance level C1), so it
runs on every backend of NewGUI.

**Typical operating system:** Solus with GNOME, since 4.3; otherwise a theme to
install on any Linux.

![NewGUI's gallery in the look Materia: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-materia-light.png)

The values below were measured in Ubuntu 24.04 with Materia 20210322 (its
variants `Materia-light` and `Materia-dark`), GTK 3.24.41 and Marco 1.26.2, from
the rendered pixels of GTK's widgets and of Marco's window frame. The code is
written from these numbers. It contains no code, image or icon of Materia or of
Marco, which are under the GPL.

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libmaterialook_plugin`,
the file `ngui-look-materia.so` and the look `materia`.

## Veils {#veils}

The theme has few colors. Its grays are black over the window, a page or a
button, in the dark variant white, each in one of a few opacities. So are its
states: what is under the mouse gets a veil, and one that is pressed a second
one.

| Opacity | Where |
| --- | --- |
| 4 % | text field, button, tab and row under the mouse |
| 8 % | button with the focus or disabled; flat button, drop-down, menu item, check box and title button under the mouse |
| 11 % | text field with the focus |
| 12 % | lines, empty progress bar, open title of a menu bar; pressed, over the veil under the mouse |
| 19 % | button on and disabled |
| 26 % | line below a field, slider and switch that are not filled, disabled marks |
| 38 % | disabled text, thumb of a scroll bar (48 % under the mouse, 60 % pressed) |
| 60 % | signs, empty check box, label of a flat button, column title |
| 70 % | signs of the title buttons |

The accent is used the same way: 16 % of it on a button that is on, 24 % on a
selected row, 12 % in the round veil around what is on, 50 % in the track of a
switch. Under the mouse a button that is on gets another 8 % of the accent, the
default button 8 % (with the focus 12 %) of the color of its text.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Window, sidebar | `#F9F9F9` | `#121212` |
| Page, list | `#FFFFFF` | `#1E1E1E` |
| Button, menu | `#FFFFFF` | `#2E2E2E` |
| Text | `#212121` | `#E2E2E2` |
| Accent, link | `#1967D2` | `#8AB4F8` |
| Visited link | `#9334E6` | `#C58AF9` |
| Thumb of a switch that is off | `#FFFFFF` | `#A0A0A0` |
| Title bar, its first row, menu bar | `#F0F0F0`, `#F6F6F6` | `#272727`, `#313131` |
| Title bar without the focus, its first row | `#EBEBEB`, `#F3F3F3` | `#1E1E1E`, `#292929` |
| Title, without the focus | `#1F1F1F`, `#5E5E5E` | `#E3E3E3`, `#A5A5A5` |
| Tool tip, text | `#6F6F6F`, `#FFFFFF` | `#595959`, `#FFFFFF` |
| Success, failure | `#1E8E3E`, `#D93025` | `#81C995`, `#F28B82` |

The accent is Materia's blue or any color the application or the system names.
The dark variant shows that color paler, with 164 % of its lightness but not more
than 76 %, which is about how the theme's two blues differ. Text on the accent is
white, and dark where white could not be read, as on the pale blue.

## Sizes {#sizes}

In pixels at 10 pt (13.3 pixels). Sizes of controls follow the font in use,
rounded to whole pixels; lines, radii and bars do not.

| Part | Size |
| --- | --- |
| Corners of buttons, menus and, at the top, of fields | radius 4 |
| Button | 36 high, 16 beside its label, 8 in a flat one, 3 around it for its shadow |
| Text field, drop-down | 36 high, with a line of 1 below it, 2 with the focus |
| Check box, radio button | 18 and 20 in a square of 24, lines of 2 |
| Switch | track 36 × 12, thumb 20 |
| Slider | groove 2, thumb 12, its veil 32 |
| Progress bar | 4 |
| Bar of a tab view | 37, the line below the selected tab 2 |
| Menu | items 28 high, the veil from side to side |
| Column title | 29 |
| Scroll bar | 17 with the line at its side, thumb 8 |
| Title bar | 32 high, the middles of its buttons 32 apart, their disks 24 |

A window has round corners of 6 at the top and a border of 2 in the color of its
title bar. Its shadow is black at 18 %, 14 wide and 6 wider than the window,
without the focus 12 wide and 5 wider; it lies evenly on all sides. The shadow of
a menu is black at 52 %, 8 wide, 3 lower and 2 smaller than the menu; that of a
button is black at 40 %, 3 wide, 1.5 lower and half a pixel smaller. The shadows
were fitted to the measured pixels.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings, as the theme does; it was measured with Noto Sans of 10 pt. How a
program or the user switches this is described for
[the Adwaita look](adwaita-look.md#fonts). The title of a window is bold.

## Differences from the theme {#differences}

- **Shadow of buttons.** Under the mouse and pressed, the theme raises a button:
  its shadow then reaches 14 pixels far. NewGUI cuts off what a view draws
  outside its rectangle, so the shadow ends after 3 pixels and only gets
  stronger.
- **Waves.** The theme lets a wave run over what is pressed. The look has no
  animations; it shows the veil the wave ends in. For the same reason states
  change at once.
- **Veil around check boxes and switches** is 32 wide, the theme's 40: with that
  room around each of them, NewGUI would lay out rows of 40 pixels.
- **Text of tabs.** All titles have the usual text color. The theme shows the
  selected one in the accent and the others paler, but NewGUI does not tell the
  look which title it draws.
- **Text of a menu bar** is that of other text; the theme's is paler while its
  menu is closed.
- **Text of a drop-down** stands about a pixel and a half above the middle:
  NewGUI places it like an item of the menu, which is lower than the field.
- **Selected text in a field** has 24 % of the accent below it, like a selected
  row. The theme writes white on the full accent, but NewGUI keeps the color of
  the text.
- **Group** has the theme's line but not its surface: NewGUI draws the content
  on the color of the window.
- **Radio items of a menu** have the box of a check mark: NewGUI does not tell
  the look which of the two an item is.
- **Scroll bar.** With nothing to scroll the theme hides the bar; NewGUI leaves
  its place empty.

## Measuring again {#measuring}

The look was measured with the tool for themes of GTK 3 that
[the look Menta](menta-look.md#measuring) describes. For Materia:

```sh
docker build --build-arg UID="$(id -u)" -t gtk3-measure libmentalook/tools/gtk3
libmentalook/tools/gtk3/run.sh build/measure \
  Materia-light=Adwaita Materia-dark=Adwaita
```
