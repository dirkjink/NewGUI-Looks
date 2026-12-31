# The look Xfce

`libxfcelook` draws NewGUI's controls and window frames after Xfce 4.0 as it came out of the
box: warm gray controls with a gradient that gets lighter downwards, a violet blue under the
mouse, small grips of lines on everything one can pull, and windows whose title stands on a tab
that hangs from the upper edge. Its ID is `xfce`, its display name "Xfce". It needs only the core
drawing profile (conformance level C1), so it runs on every backend of NewGUI.

**Typical operating system:** Linux with [Xfce](https://en.wikipedia.org/wiki/Xfce) 4.0 of 2003,
such as Debian 3.1, in which it was measured.

![NewGUI's gallery in the look Xfce: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-xfce-light.png)

The values below were measured in Debian 3.1, from the pixels of a small program that shows
GTK's controls, menus and windows in every state: in the theme's own colors, with a green in
place of the blue, and with dark windows. The code is written from these numbers. It contains
no code, image or font of Xfce. The look is not made by those who made Xfce, and differs from
the original [in many places](#differences).

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libxfcelook_plugin`,
the file `ngui-look-xfce.so` and the look `xfce`.

## Shades {#shades}

Every box has five shades of its own color: the color with its lightness and its saturation
multiplied by a factor. The look calculates them in the same way, so that they fit any color. They
are within 1 of 255 of the pixels, for the gray, the blue, a green and dark windows.

| Shade | Factor | Of a control | Pressed | In the accent |
| --- | --- | --- | --- | --- |
| Color | 1 | `#EAE7E4` | `#BFBDBB` | `#606080` |
| Light edge | 1.3 | `#FFFFFF` | `#F7F6F6` | `#7D7DA6` |
| Dark line | 0.7 | `#AAA29A` | `#878482` | `#464656` |
| Between the two: the other edge, and the corners | their mean | `#D5D1CD` | `#BFBDBC` | `#62627E` |
| Gradient | from 0.8 above to 1.8 below | from `#C4BEB7` to `#F9F8F7` | from `#A19E9C` | from `#57576C` |

The gradient begins at the first pixel of the box, line included, and would reach its last color
one pixel below it. The table has it for the third row of a button of 29 pixels and, for the
control, the third from below.

## Controls {#controls}

| State | A button |
| --- | --- |
| At rest | a dark line with a lighter pixel in each corner; in it a light edge above and at the left and a darker one below and at the right; the gradient |
| Under the mouse | the same in the accent, with white text |
| Pressed or on | the same in the darker gray, with the light edge below and at the right |
| With the focus | a line of black dots 4 from the edge |
| Default button | as at rest |
| Disabled | as at rest, with gray text and a white copy below it |

Flat buttons, as in tool bars, show nothing of this until the mouse is over them. A drop-down is a
button with two small triangles, one up and one down. The two buttons of a spinner stand above each
other and are flat, without the gradient. Check boxes and radio buttons have a dark edge above and
at the left and a light one on the other sides; the face is white, gray under the mouse, and the
mark is black, also when disabled. Text fields have a dark line and in it a second, lighter
one; they show the focus only by their cursor.

A slider moves in a pressed groove as thick as itself; its thumb has five pairs of lines and takes
the accent under the mouse. A scroll bar looks the same, with a gradient across it, but its thumb
answers neither to the mouse nor to a press. With nothing to scroll the thumb takes the whole bar.
What is done in a progress bar is a box in the accent, in a groove that has the gradient too. The
chosen tab has the color of the page and is open to it, the others are darker and stand 2 pixels
lower. The titles of columns are buttons; the triangle in one points down when the smallest
value is at the top.

A chosen item of a menu and the open title of a menu bar are boxes in the accent, with line, edges
and gradient. Chosen rows of a list are flat. Groups have a dark line with a white copy a pixel to
the lower right.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, controls, menus, tool tips | `#EAE7E4` | `#3C3A38` |
| Pressed, on, grooves; tabs that are not chosen; tab of a window without the focus | `#BFBDBB` | `#2C2A28` |
| Lists, text fields | `#FFFFFF` | `#282624` |
| Disabled text fields | `#EAE7E4` | `#3C3A38` |
| Text, marks | `#000000` | `#E6E6E6` |
| Disabled text | `#7F7F79` | `#8C8C86` |
| What is chosen or under the mouse, progress, title | `#606080`, with white text | the same |

The accent of the system takes the place of the blue everywhere; the text on it is black or
white, whichever can be read.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use, rounded to
whole pixels; lines, scroll bars and window frames do not.

| Part | Size |
| --- | --- |
| Button | a line of the font, and 14 |
| Drop-down | a line of the font, and 12, in Xfce 16; its triangles 7 × 4 |
| Text field | a line of the font, and 10 |
| Check box, radio button | 11 |
| Mark of a menu's item | 12 × 11 |
| Slider | a groove of 17; the thumb 31 × 15 |
| Switch | 40 × 17 |
| Progress bar | 20 high |
| Tab | a line of the font, and 14 |
| Item of a menu | a line of the font, and 6, in Xfce 4 |
| Titles of columns | 29 |
| Triangle of a tree's row | 9 × 5 |
| Scroll bar | 17; the arrows 7 |
| Lines of a grip | 5 long in a slider, 7 in a scroll bar, 4 between two views |
| Window frame | 6 |
| Title bar | 22 with its two lines |
| Buttons of a window | 17 × 17, 2 apart, 3 from the upper and 6 from the right edge |

## Window frame {#frame}

The frame is the one Xfce's window manager xfwm4 draws in its default theme: a black line with
stepped corners around a border in the color of windows, which has a white edge above and at the
left and two darker ones below and at the right. The title is bold, white and in the middle of a
tab in the accent, which hangs from the upper line, begins 12 pixels beside the left edge, ends 5
before the buttons and has round lower corners. A thin line parts the title bar from the content.
Both lower corners of the window have an angle in the accent, 15 pixels long.

At the right end stand the signs that minimize, maximize and close, black with two shades below
them. They have no box until one is pressed; the mouse alone changes nothing. What would do
nothing is left out; floating windows have the button that closes alone. Without the focus the tab
and the corners have the darker gray, the title is black and the signs are gray. Windows without a
title bar have the frame all around.

The frame and the upper 3 rows resize the window, by the corner within 20 pixels of it. There is
no shadow.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; all labels but the title of the window are plain. How a program or the user switches
fonts is described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **The source:** only the Xfce of Debian 3.1 was measured, version 2.1.10 of its GTK engine with
  GTK 2.6, xfwm4 4.0.6 and the font Bitstream Vera Sans. Other releases and Xfce's many other
  themes look different.
- **Dark variant:** Xfce 4.0 has none, but its engine draws on dark windows too. The dark colors
  here are chosen; the shades of them follow the engine.
- **Accent:** the theme has one blue. Here the system's accent takes its place.
- **Window buttons:** xfwm4 has three more at the left end, which open the window's menu, keep the
  window on all desktops and roll it up. NewGUI knows none of them. Here the tab begins there, as
  it does in xfwm4 when these buttons are switched off.
- **Drop-downs** stay gray under the mouse, because NewGUI keeps their text black. In GTK they
  take the blue as buttons do.
- **Height of a drop-down:** it is 4 pixels lower than in GTK and items of menus are 2 higher,
  so that its text, which NewGUI places like an item of a menu, stands near the middle.
- **Mixed check box** has a gray square. In GTK it looks as if it were off.
- **Chosen rows** are always in the accent. In GTK they have the darker gray while the list has no
  focus.
- **Focus of a list** is a line in the accent around it, because NewGUI does not draw one around the
  row. In GTK dots surround the row.
- **Focus of check boxes and radio buttons** is inside the box. GTK draws dots around the label.
- **Focus of a slider** is a line of dots in its thumb. GTK draws it around the whole slider.
- **Focus of a drop-down** is a line of dots right beside its edge. In GTK it lies 4 pixels inside.
- **Sliders:** the part before the value is colored only if the program gives a color for it. GTK
  never colors it.
- **Titles of columns** do not take the accent under the mouse: NewGUI does not tell the look that
  the mouse is over one.
- **Line between items of a menu** is NewGUI's.
- **Radio items of a menu** have a check mark like the others: NewGUI does not tell the look which
  of the two an item is.
- **Chosen text** has a pale tone of the accent behind it, because NewGUI keeps the color of the
  text. In GTK the text turns white on the blue.
- **Progress bars** without a known end do not move: a look gets no course of time.
- **Bars in the cells of a list** have a pale tone of the accent, since NewGUI writes text over
  them.
- **Status bars** have no line around them, and no slanting lines in the corner by which one resizes
  the window. Here the frame alone does.
- **Switches** have no model in GTK 2: a slider with two places.
- **Links** are blue, violet once visited, and lighter in dark colors. The theme has no color
  for them.
- **Invalid text field** has a red line, `#B00020`, or `#FF8A8A` in dark colors. GTK has no color
  for it.

## Measuring again {#measuring}

`libxfcelook/tools/measure/` holds what the values were measured with: a container with 55
packages of Debian 3.1, `controls.py`, which shows GTK's controls and windows, `mouse.py`,
which moves the mouse, and the scripts that start them without a screen or a network. The packages
come from Debian's archive; `SHA256` has the checksum of each. Xfce's engine and window manager
are under the GNU General Public License, GTK is under the GNU Lesser General Public License. The
repository contains nothing of them.

```sh
cd libxfcelook/tools/measure
docker build -t xfce-measure .     # downloads the packages
./run.sh ~/measure > ~/measure.txt       # needs Python with Pillow
```

It takes about twenty seconds. The text shows the parts of the pictures the values were read
from, a character for each pixel, with the colors below; `names.txt` beside the pictures
has GTK's names of its colors and the sizes its controls ask for.
