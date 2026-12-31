# The look Raleigh

`libraleighlook` draws NewGUI's controls and window frames after Raleigh, the look GTK 2 has when
no theme is chosen: flat boxes in a warm gray, a white line above and at the left, a black one below
and at the right, and a sunk groove around everything that moves. Its windows follow the theme the
window manager Metacity takes by default, with a striped title in the accent. Its ID is `raleigh`,
its display name "Raleigh". It needs only the core drawing profile (conformance level C1), so it
runs on every backend of NewGUI.

**Typical operating system:** Linux with [GTK](https://en.wikipedia.org/wiki/GTK) 2 and no theme
chosen, such as Debian 3.1, in which it was measured.

![NewGUI's gallery in the look Raleigh: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-raleigh-light.png)

The values below were measured in Debian 3.1, from the pixels of a small program that shows
GTK's controls, menus and windows in every state: in its own colors, with a green in
place of the blue, and with dark windows. The code is written from these numbers. It contains
no code, image or font of GTK or Metacity. The look is not made by those who made them, and differs
from the original [in many places](#differences).

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libraleighlook_plugin`,
the file `ngui-look-raleigh.so` and the look `raleigh`.

## Shades {#shades}

Every box has three shades of its own color: the color with its lightness and its saturation
multiplied by a factor. The look calculates them in the same way, so that they fit any color. They
are within 1 of 255 of the pixels, for the grays, the blue, a green and dark windows. There are no
gradients.

| Shade | Factor | Of a control | Under the mouse | Pressed | In the accent |
| --- | --- | --- | --- | --- | --- |
| Color | 1 | `#DCDAD5` | `#EEEBE7` | `#C4C2BD` | `#4B6983` |
| Light line | 1.3 | `#FFFFFF` | `#FFFFFF` | `#FBFBFA` | `#5B89B1` |
| Dark line | 0.7 | `#9E9A91` | `#AFA699` | `#8C8982` | `#3A4956` |
| Pale line in check boxes | the mean of the two | `#CFCDC8` | `#D7D3CC` | `#C3C2BE` | `#4B6983` |

## Boxes {#boxes}

| Box | Above and at the left | Below and at the right | Where |
| --- | --- | --- | --- |
| Raised | light | black, within it dark | buttons, thumbs, titles of columns, pages of tabs, the menu bar, the bar of what is done |
| Sunk | dark, within it black | light, within it the color of the window | text fields, lists, check boxes, what is pressed or on |
| Groove | dark | light | sliders, scroll bars, progress bars |

The black lines stay black in every color, also in dark windows.

## Controls {#controls}

| State | A button |
| --- | --- |
| At rest | a raised box |
| Under the mouse | the same, lighter |
| Pressed or on | a sunk box in the darker gray |
| With the focus | a line of black dots 3 from the edge |
| Default button | a black line around the raised box |
| Disabled | as at rest, with gray text and a white copy below it |

Flat buttons, as in tool bars, show nothing of this until the mouse is over them. A drop-down is a
button with a thin groove and behind it two small triangles, one up and one down. The two buttons of
a spinner share one black line; each has a light line above and a dark one below. Check boxes are
sunk and have a check mark, radio buttons are round with a dot; the face is white, darker while it is
pressed, and the mark is black, gray when disabled. Text fields show the focus only by their cursor.

The thumb of a slider has a thin groove across its middle, that of a scroll bar has none; both get
lighter under the mouse and stay so while they are held. With nothing to scroll the thumb takes the
whole bar, and the arrows stay black. The chosen tab has the color of the page and is open to it, the
others are darker and stand 2 pixels lower. The titles of columns are buttons; the triangle in one
points down when the smallest value is at the top.

A chosen item of a menu, the open title of a menu bar and the chosen rows of a list are flat in the
accent. Menus have a black line around them. Groups have a dark line with a white copy a pixel to
the lower right. The handle between two views has a column of seven dots.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, controls, menus | `#DCDAD5` | `#3C3B3A` |
| Under the mouse | `#EEEBE7` | `#4C4B49` |
| Pressed, on, grooves; tabs that are not chosen | `#C4C2BD` | `#2E2D2C` |
| Lists, text fields | `#FFFFFF` | `#262524` |
| Disabled text fields | `#EEEBE7` | `#3C3B3A` |
| Text, marks | `#000000` | `#E6E6E6` |
| Disabled text | `#757575` | `#8C8C8C` |
| What is chosen, progress, title | `#4B6983`, with white text | the same |
| Tool tips | `#EEE1B3` | `#4C4B49` |

The accent of the system takes the place of the blue everywhere; the text on it is black or
white, whichever can be read.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use, rounded to
whole pixels; lines, scroll bars and window frames do not.

| Part | Size |
| --- | --- |
| Button | a line of the font, and 10 |
| Drop-down | a line of the font, and 12; its triangles 7 × 4 |
| Text field | a line of the font, and 8 |
| Check box, radio button | 13 |
| Mark of a menu's item | 8 × 7 |
| Slider | a groove of 16; the thumb 31 × 14 |
| Switch | 40 × 16 |
| Progress bar | 20 high |
| Tab | a line of the font, and 10 |
| Item of a menu | a line of the font, and 6, in GTK 4 |
| Titles of columns | 24 |
| Triangle of a tree's row | 9 × 5 |
| Scroll bar | 16; the arrows 7 × 4 |
| Dots between two views | 3 × 3, 5 apart |
| Window frame | 4 |
| Title bar | 19 with its two lines |
| Buttons of a window | 16 × 16, 2 apart, 1 from the upper and 3 from the right edge |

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

- **The source:** only Debian 3.1 was measured, with GTK 2.6.4, Metacity 2.8.8 and the font
  Bitstream Vera Sans. Other releases can look different.
- **Dark variant:** GTK 2 has none, but it draws on dark windows too. The dark colors
  here are chosen; the shades of them follow GTK.
- **Accent:** GTK has one blue. Here the system's accent takes its place.
- **Window menu:** Metacity has a button with the window's icon at the left end, which opens the
  window's menu. NewGUI does not know it. Here the box of the title begins there.
- **Shadow of a window's signs:** Metacity's is blurred. Here it is two faint copies of the sign.
- **Default button:** the black line takes a pixel of the button, because NewGUI has no room around
  it. In GTK it lies outside, and the button is 2 pixels higher.
- **Items of a menu** are 2 pixels higher than in GTK, so that the text of a drop-down, which NewGUI
  places like an item of a menu, stands near the middle.
- **Buttons of a spinner** have a black line all around them. In GTK they stand in the frame of the
  field and have it at the sides and above.
- **Chosen rows** are always in the accent. In GTK they have a gray, `#9C9A94`, while the list has
  no focus.
- **Focus of a list** is a line in the accent around it, because NewGUI does not draw one around the
  row. In GTK dots surround the row.
- **Focus of check boxes and radio buttons** is inside the box. GTK draws dots around the label.
- **Focus of a slider** is a line of dots in its thumb. GTK draws it around the whole slider.
- **Focus of a drop-down** is a line of dots right beside its edge. In GTK it lies further inside.
- **Sliders:** the part before the value is colored only if the program gives a color for it. GTK
  never colors it.
- **Titles of columns** do not get lighter under the mouse: NewGUI does not tell the look that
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
- **Links** are blue, violet once visited, and lighter in dark colors. They were not measured.
- **Invalid text field** has a red line, `#B00020`, or `#FF8A8A` in dark colors. GTK has no color
  for it.

## Measuring again {#measuring}

`libraleighlook/tools/measure/` holds what the values were measured with: a container with 52
packages of Debian 3.1, `controls.py`, which shows GTK's controls and windows, `mouse.py`,
which moves the mouse, and the scripts that start them without a screen or a network. The packages
come from Debian's archive; `SHA256` has the checksum of each. Metacity is under the GNU General
Public License, GTK is under the GNU Lesser General Public License. The repository contains nothing
of them.

```sh
cd libraleighlook/tools/measure
docker build -t raleigh-measure .     # downloads the packages
./run.sh ~/measure > ~/measure.txt       # needs Python with Pillow
```

It takes about twenty seconds. The text shows the parts of the pictures the values were read
from, a character for each pixel, with the colors below; `names.txt` beside the pictures
has GTK's names of its colors and the sizes its controls ask for.
