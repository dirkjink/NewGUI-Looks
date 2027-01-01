# The look ThinIce

`libthinicelook` draws NewGUI's controls and window frames after ThinIce, a theme for GTK 2: controls
in a cool gray with thin edges of light and shade, no gradients, handles with two slanted corners and
two slashes on sliders and scroll bars, and a blue triangle in the corner of the default button. The
theme has no window frame of its own; the one here is Simple, the frame the window manager Metacity
draws when no other is chosen. Its ID is `thinice`, its display name "ThinIce". It needs only the
core drawing profile (conformance level C1), so it runs on every backend of NewGUI.

**Typical operating system:** Linux with [GNOME](https://en.wikipedia.org/wiki/GNOME), where one
could choose it as a theme, such as Debian 3.1, in which it was measured.

![NewGUI's gallery in the look ThinIce: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-thinice-light.png)

The values below were measured in Debian 3.1, from the pixels of a small program that shows
GTK's controls, menus and windows in every state: in the theme's own colors, with a green in
place of the blue, and with dark windows. The code is written from these numbers. It contains
no code, image or font of the theme, GTK or Metacity. The look is not made by those who made them,
and differs from the original [in many places](#differences).

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libthinicelook_plugin`,
the file `ngui-look-thinice.so` and the look `thinice`.

## Shades {#shades}

Every box has two shades of its own color: the color with its lightness and its saturation
multiplied by a factor. The look calculates them in the same way, so that they fit any color. There
are no gradients.

| Shade | Factor | Of a control | Under the mouse | Pressed | In the accent |
| --- | --- | --- | --- | --- | --- |
| Color | 1 | `#D3D3DD` | `#E5E5F7` | `#C1C1CC` | `#336699` |
| Light line | 1.3 | `#FFFFFF` | `#FFFFFF` | `#FFFFFF` | `#3585D4` |
| Dark line | 0.7 | `#8E8EA1` | `#8686C8` | `#838393` | `#2E4760` |

## Boxes {#boxes}

All lines are one pixel wide.

| Box | Above and at the left | Below and at the right | Where |
| --- | --- | --- | --- |
| Raised | light | dark | buttons, check boxes, handles, titles of columns, tabs and their pages, menus and menu bars |
| Sunk | dark | light | what is on, pressed buttons, text fields, lists, progress bars, the grooves of sliders and scroll bars |
| Flat | dark | dark | groups, disabled check boxes |

## Controls {#controls}

| State | A button |
| --- | --- |
| At rest | a raised box |
| Under the mouse | the same, lighter |
| Pressed or on | a sunk box in the darker gray |
| With the focus | every other pixel of a line 3 from the edge is black |
| Default button | a triangle in the accent, with edges, in the upper left corner |
| Disabled | as at rest, or sunk when it is on; gray text with a light copy a pixel to the lower right |

Flat buttons, as in tool bars, show nothing of this until the mouse is over them. A drop-down is a
button with the edges of a triangle at its right; they are the same when it is disabled. The two
buttons of a spinner are raised boxes, whose arrows are a pixel nearer to each other than the middle
of each. Text fields show the focus only by their cursor.

A check box is a small raised box, and one that is on a sunk one in the darker gray: there is no
mark in it. One that is neither on nor off is a line with a light copy. A radio button is the same,
but round. Disabled check boxes have a single line around them. An item of a menu that is marked has
a check box that is on, whose edges are shades of the accent while the item is chosen.

Sliders and scroll bars are sunk boxes in the darker gray. Their handle is a raised box without its
upper left and its lower right corner, with two slashes in the middle; it gets lighter under the
mouse and stays so while it is held. With nothing to scroll it takes all the room between the
buttons, and the arrows stay black. A progress bar is flat in the accent within a sunk box, 3 pixels
from its edges.

The chosen tab has the color of the page and is open to it, the others are darker and stand two
pixels lower. The titles of columns are buttons; the triangle in one points down when the smallest
value is at the top. The triangles of a tree have a black line and the color of the list inside.

A chosen item of a menu, the open title of a menu bar and the chosen rows of a list are flat in the
accent. The handle between two views has five sunk dots.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, controls, menus | `#D3D3DD` | `#3C3C46` |
| Under the mouse | `#E5E5F7` | `#4A4A58` |
| Pressed; bars; tabs that are not chosen | `#C1C1CC` | `#2F2F38` |
| Inside check boxes and radio buttons that are on | `#C1C1CC` | the accent |
| Lists, text fields | `#E5E5F7` | `#26262E` |
| Tool tips | `#EEE1B3` | `#4A4A58` |
| Text, arrows | `#000000` | `#E6E6E6` |
| Disabled text | `#747474` | `#8C8C96` |
| What is chosen, progress, title | `#336699`, with white text | the same |

The accent of the system takes the place of the blue everywhere; the text on it is black or
white, whichever can be read.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use, rounded to
whole pixels; lines, scroll bars and window frames do not.

| Part | Size |
| --- | --- |
| Button | a line of the font, and 10; the triangle of the default one 9 × 9 |
| Drop-down | a line of the font, and 10; its triangle 10 × 9 |
| Text field | a line of the font, and 8 |
| Check box | 10, disabled 11 |
| Radio button | 11 |
| Slider | 13 high; the handle 31 × 11 |
| Switch | 40 × 13 |
| Progress bar | 20 high |
| Tab | a line of the font, and 11 |
| Item of a menu | a line of the font, and 4 |
| Titles of columns | 25 |
| Triangle of a tree's row | 9 × 5 |
| Scroll bar | 13; the arrows 5 × 3 |
| Dots between two views | 3 × 3, 8 apart |
| Title bar | 19, with a box of 15 for the title |
| Window frame | 4 |
| Buttons of a window | 16 × 16, 2 apart, 3 from the right edge; the signs 10 × 10 |

## Window frame {#frame}

The frame is the one Metacity draws in the theme named Simple, which it takes when no other
is chosen: a black line around a border in the color of windows, which has a white edge above and at
the left and a dark one below and at the right. The title is plain, white and in the middle of a box
15 pixels high. The box has the accent, in every other row with a tenth of black, and around it a
line with six tenths of black. It ends 2 pixels before the buttons.

At the right end stand the signs that minimize, maximize and close, black with a faint shadow. They
have no box until one is pressed; the mouse alone changes nothing. What would do nothing is left
out; floating windows have the button that closes alone. Without the focus the box has shades of the
window's color and the title is dark gray; the rest stays. Windows without a title bar have the
frame all around.

The frame and the upper 2 rows of the title bar resize the window, by the corner within 20 pixels of
it; above the buttons only the black line does. There is no shadow around the window.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; all labels and the title of the window are plain. How a program or the user switches
fonts is described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **The source:** only Debian 3.1 was measured, with GTK 2.6.4, Metacity 2.8.8, the engine ThinIce
  2.6.1, GNOME's themes 2.8.2 and the font Bitstream Vera Sans. Other releases can look different.
  The version for GTK 1 was not measured.
- **Dark variant:** the theme has none, but its engine draws on dark windows too. The dark colors
  here are chosen; the shades of them follow the engine. What is on has the accent inside, because
  the darker gray alone could not be told from a dark window.
- **Accent:** the theme has one blue. Here the system's accent takes its place.
- **Window frame:** the theme has none of its own. Here Metacity's Simple goes with it, in the
  theme's colors.
- **Window menu:** Metacity has a triangle at the left end of the title bar, which opens the
  window's menu. NewGUI does not know it. Here the title's box begins there.
- **Drop-downs** follow GTK's option menus. Its newer combo boxes have a line and a solid arrow, 9
  × 5.
- **The dots of the focus in a drop-down** lie a pixel from its edge, nearer than in a button:
  NewGUI puts a bar into it that covers what is further inside.
- **Focus of a drop-down** surrounds its triangle too. In GTK it ends before it.
- **Focus of check boxes and radio buttons** is dots around the sign. GTK draws them around the
  label.
- **Check boxes and radio buttons under the mouse:** GTK makes the whole row lighter, with the
  label. Here only the sign gets lighter.
- **Disabled check boxes** that are on are darker inside. In GTK they look like those that are
  off.
- **Focus of a slider** is dots in its handle, in the place of the slashes. GTK draws them around
  the whole slider.
- **Chosen rows** are always in the accent. In GTK they are gray, `#808080`, while the list has no
  focus.
- **Focus of a list** is a line in the accent inside its edge, because NewGUI does not draw one
  around the row. In GTK white dots surround the row.
- **Tabs** have their own line at each side. In GTK neighbors share one.
- **Sliders:** the part before the value is colored only if the program gives a color for it. GTK
  never colors it.
- **Titles of columns** do not get lighter under the mouse: NewGUI does not tell the look that the
  mouse is over one.
- **Marks of a menu:** an item that can be marked but is not has no empty box, and radio items
  have the box of the others: NewGUI does not tell the look what an item is.
- **Chosen text** has a pale tone of the accent behind it, because NewGUI keeps the color of the
  text. In GTK the text turns white on the blue.
- **Progress bars** without a known end do not move: a look gets no course of time.
- **Bars in the cells of a list** have a pale tone of the accent, since NewGUI writes text over
  them.
- **Status bars** have no edges, and no stripes in the corner by which one resizes the window.
  Here the frame alone does.
- **Switches** have no model in GTK 2: a slider with two places.
- **Links** are blue, violet once visited, and lighter in dark colors. They were not measured.
- **Invalid text field** has a red line, `#B00020`, or `#FF8A8A` in dark colors. GTK has no color
  for it.

## Measuring again {#measuring}

`libthinicelook/tools/measure/` holds what the values were measured with: a container with
packages of Debian 3.1, `controls.py`, which shows GTK's controls and windows, `mouse.py`,
which moves the mouse, and the scripts that start them without a screen or a network. The packages
come from Debian's archive; `SHA256` has the checksum of each. ThinIce and Metacity are under the GNU
General Public License, GTK is under the GNU Lesser General Public License. The repository contains
nothing of them.

```sh
cd libthinicelook/tools/measure
docker build -t thinice-measure .        # downloads the packages
./run.sh ~/measure > ~/measure.txt    # needs Python with Pillow
```

The text shows the parts of the pictures the values were read from, a character for each pixel,
with the colors below; `names.txt` beside the pictures has GTK's names of its colors and the sizes
its controls ask for. Most patterns in the look's tests are such parts. The pictures of two runs
differ only in whether the number of a spinner is marked; no value was read there.
