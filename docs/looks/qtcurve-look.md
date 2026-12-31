# The look QtCurve

`libqtcurvelook` draws NewGUI's controls and window frames after QtCurve, a style for KDE that also
brings a window frame: round boxes with soft gradients in a warm gray, a glow in the accent around
what is under the mouse, arrows without boxes in scroll bars, and title bars in the accent. QtCurve
has many settings; this is what one sees without changing any. Its ID is `qtcurve`, its display name
"QtCurve". It needs only the core drawing profile (conformance level C1), so it runs on every
backend of NewGUI.

**Typical operating system:** Linux with [KDE](https://en.wikipedia.org/wiki/KDE) 4 and the style
QtCurve chosen, such as Debian 7, in which it was measured.

![NewGUI's gallery in the look QtCurve: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-qtcurve-light.png)

The values below were measured in Debian 7, from the pixels of a small program that shows KDE's
controls, menus and windows in every state: in KDE's own colors, with a green in place of the blue,
and with dark colors. The code is written from these numbers. It contains no code, image or font of
QtCurve or KDE. The look is not made by those who made them, and differs from the original
[in many places](#differences).

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libqtcurvelook_plugin`,
the file `ngui-look-qtcurve.so` and the look `qtcurve`.

## Shades {#shades}

Every line and every gradient is a shade of a color: the color with its lightness and its
saturation multiplied by a factor. The look calculates them in the same way, so that they fit any
color. They are within 2 of 255 of the pixels for the grays, the blue, a green and dark windows.

| Shade | Factor | Of a button | Of the window | Of the accent |
| --- | --- | --- | --- | --- |
| Color | 1 | `#DFDCD9` | `#D6D2D0` | `#43ACE8` |
| Line | 0.748 | `#AAA59F` | `#A39C99` | `#2E82B1` |
| Light line | 1.157 | `#FFFFFF` | `#F5F4F3` | – |
| Arrows under the mouse, line of what is done | 0.84 | – | – | `#2B94D0` |
| Glow around a control | 1.067, 65 % opaque | – | – | `#7FBFE5` on a window |
| Dark line beside a box | 0.945 | – | `#CAC6C5` | – |
| Light line below a hollow | 1.055 | – | `#E1DEDD` | – |

| Gradient | From | To |
| --- | --- | --- |
| Button, thumb, check box | 1.03 | 0.975 |
| Under the mouse | 1.06 | 1.005 |
| Pressed or on | 0.865 | 0.817 |
| Groove | 0.86 | 0.925 |
| Chosen tab above its page | 1.03 | 1 |
| Other tabs above their page | 0.93 | 0.895 |
| Chosen row | 1.29 | 0.91 |
| Upper 10 rows of a title bar | 1.193 | 1 |

## Controls {#controls}

| State | A button |
| --- | --- |
| At rest | a round box with a dark line, a light one inside it above and at the left, and a dark line outside below and at the right |
| Under the mouse | lighter, its line in the accent, a glow of the accent around it |
| Pressed or on | darker, without the light line, in a hollow: dark above and at the left, light below and at the right |
| With the focus, default button | as at rest, with the line and the glow of the accent |
| Disabled | made from the color of the window, with gray text |

Flat buttons, as in tool bars, show nothing of this until the mouse is over them. A drop-down is a
button with an arrow; under the mouse the arrow has the accent. Check boxes and radio buttons have
the colors of a button and a sign in the color of the text. Text fields have a dark line above and at
the left and a faint one at the other sides; under the mouse and with the focus the line has the
accent, with a pale one inside it. The arrows of a spinner stand in a text field.

Sliders and scroll bars have a groove of 5 pixels. The part of a slider before the value has the
accent. The thumbs are buttons with three lines, and get the line of the accent under the mouse and
while they are held. The arrows of a scroll bar have no box; under the mouse they have the accent.
With nothing to scroll the thumb takes the whole length in the color of the window.

The chosen tab is open to its page; the others are darker and stand 2 pixels lower. The titles of
columns are flat and get darker in the last rows; the line below a pressed one has the accent. The
arrow in one points down when the smallest value is at the top. Lines between columns and between
groups fade towards their ends.

The chosen item of a menu is gray and fades into the menu towards the right. An item that is on has a
whole check box before it. Groups have a bold label above a surface a little darker than the window,
with a line that fades towards the bottom. The handle between two views is a light dot.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows | `#D6D2D0` | `#3C3C3C` |
| Buttons | `#DFDCD9` | `#3C3C3C` |
| Lists, text fields | `#FFFFFF` | `#262626` |
| Menus | `#D9D6D4` | `#3D3D3D` |
| What is chosen in a menu | `#B8B3B0` | `#333333` |
| Text, marks | `#221F1E` | `#E6E6E6` |
| Disabled text | `#908D8B` | `#727272` |
| What is chosen, progress, title bar | `#43ACE8`, with white text | the same |
| Tool tips | `#181513`, with `#E7FDFF` | the same |
| Links, visited | `#0057AE`, `#644A9B` | `#7FB8F0`, `#C0A8E8` |

The accent of the system takes the place of the blue everywhere; the text on it is black or
white, whichever can be read. White on KDE's blue has a contrast of 2.5 : 1 only, as in the
original.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use, rounded to
whole pixels; lines, scroll bars and window frames do not.

| Part | Size |
| --- | --- |
| Button, drop-down | 23 with 1 around it for the glow; corners of 5 |
| Arrow | 7 × 5 |
| Text field | 20 |
| Check box, radio button | 15 with 1 around it |
| Slider | a groove of 5; the thumb 21 × 13 with 1 around it; marks 3 long |
| Switch | 40 × 15 |
| Progress bar | 22 with 1 around it |
| Tab bar | 23 with the upper edge of the page |
| Item of a menu | a line of the font, and 6; its label 28 from the edge |
| Titles of columns | 21 |
| Scroll bar | 15 |
| Dot between two views | 5 |
| Window frame | 4; corners of 6 |
| Title bar | 19 |
| Buttons of a window | 13 × 13, 4 apart, the last one 20 from the others; 3 from the edges |

## Window frame {#frame}

The frame has no lines: it is the accent, or without the focus the color of the window, with round
corners and a title bar that gets lighter in its upper 10 rows. The title is plain and in the
middle.

At the right end stand the buttons that minimize, maximize and close: disks in a shade of the frame
with a dark line and a sign, in the color of the title but fainter. Under the mouse the sign gets its
full color, and the cross of the button that closes gets red, `#BE5252`. A pressed button is darker,
and its sign moves by a pixel to the lower right. What would do nothing is left out; floating windows
have the button that closes alone. Windows without a title bar have the frame all around.

The frame and the upper 3 rows of the title bar resize the window, by the corner within 16 pixels of
it. There is no shadow around the window.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; the labels of groups are bold, all others and the title of the window plain. How a program
or the user switches fonts is described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **The source:** only Debian 7 was measured, with QtCurve 1.8.12, KDE's window manager 4.8.4, Qt
  4.8.2 and the font DejaVu Sans. Other releases can look different.
- **Settings:** QtCurve can change nearly everything one sees. Only what it comes with is drawn.
- **Dark variant:** QtCurve has none of its own; it takes the colors of KDE. The dark ones here are
  chosen, the shades of them follow QtCurve.
- **Accent:** the system's accent takes the place of KDE's blue, also in title bars, which have a
  color of their own in KDE. The title bar of dark windows has the accent too.
- **Window menu:** at the left end QtCurve has two more buttons, for the window's menu and to show
  the window on all desktops. NewGUI does not know them.
- **Glow of a window's buttons:** in QtCurve a faint light goes beyond the disk under the mouse.
  Here only the disk gets lighter.
- **Shadow of the title:** without the focus QtCurve draws a faint one. Here it is missing.
- **Default button:** its glow is a little stronger than in QtCurve, the same as with the focus.
- **Text of a drop-down** stands a pixel below the middle, because NewGUI places it like an item of a
  menu.
- **Spinners:** in QtCurve the arrows stand in the field of the number. In NewGUI the buttons are
  beside it, so they have a field of their own.
- **Scroll bars** have one arrow at each end. In QtCurve one stands before the bar and two behind it.
- **Chosen rows** always have the strong color. In QtCurve they are paler while the list has no
  focus.
- **Focus of a list** is a line in the accent around it, because NewGUI does not draw one around the
  row.
- **Titles of columns** do not change under the mouse: NewGUI does not tell the look that the mouse
  is over one. In QtCurve the line below gets the accent.
- **Groups** have one color, the mean of QtCurve's gradient, because the views in them draw their
  background in one color.
- **Tabs at the right of a page** were not measured; they have the gradient of those below it.
- **Line between items of a menu** is NewGUI's. In QtCurve it fades towards its ends.
- **Radio items of a menu** have a check box like the others: NewGUI does not tell the look which of
  the two an item is.
- **Chosen text** has a pale tone of the accent behind it, because NewGUI keeps the color of the
  text. In KDE the text turns white on the blue.
- **Progress bars** without a known end do not move: a look gets no course of time.
- **Bars in the cells of a list** have a pale tone of the accent, since NewGUI writes text over
  them.
- **Corner of a window:** in QtCurve a small triangle in the lower right corner of the content
  resizes the window. Here the frame alone does.
- **Switches** have no model in KDE 4: a groove with the thumb of a slider.
- **Links** of dark windows are chosen, not measured.
- **Invalid text field** has a red line, `#BF0303`, or `#FF8A8A` in dark colors. QtCurve has none.

## Measuring again {#measuring}

`libqtcurvelook/tools/measure/` holds what the values were measured with: a container with KDE's
window manager and QtCurve of Debian 7, `controls.py`, which shows the controls and windows and moves
the mouse, and the scripts that start it without a screen or a network. The packages come from
Debian's archive. QtCurve and KDE's window manager are under the GNU General Public License. The
repository contains nothing of them.

```sh
cd libqtcurvelook/tools/measure
docker build -t qtcurve-measure .     # downloads the packages
./run.sh ~/measure > ~/measure.txt       # needs Python with Pillow
```

It takes about half a minute. The text shows the parts of the pictures the values were read
from, a character for each pixel, with the colors below; `names.txt` beside the pictures
has KDE's colors and says where each control lies.
