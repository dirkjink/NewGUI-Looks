# The look Industrial

`libindustriallook` draws NewGUI's controls and window frames after Industrial, the theme of
Ximian: flat, nearly white controls with a fine gray line, small grips of dots on everything
one can pull, white progress bars, and a steel blue title bar. Its ID is `industrial`, its
display name "Industrial". It needs only the core drawing profile (conformance level C1), so
it runs on every backend of NewGUI.

**Typical operating system:** Linux with
[Ximian Desktop 2](https://en.wikipedia.org/wiki/Ximian), a GNOME for several distributions.
After Novell had bought Ximian, the GNOME of Novell Linux Desktop 9
[looked much like it](https://lwn.net/Articles/110442/).

![NewGUI's gallery in the look Industrial: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-industrial-light.png)

The values below were measured in Debian 3.1, from the pixels of a small program that shows
GTK's controls, menus and windows in every state: in the theme's own colors, with a green in
place of the blue, and with dark windows. The code is written from these numbers. It contains
no code, image or font of Ximian. The name says what the look was measured from. The look is
not made by those who made Industrial, and differs from their theme
[in many places](#differences).

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libindustriallook_plugin`,
the file `ngui-look-industrial.so` and the look `industrial`.

## Tones {#tones}

Industrial has hardly any colors of its own. A line, a groove or a grip is the color of the
surface it is on with some black in it, or with some white if the surface is dark. The look
calculates them in the same way, so that they fit any surface.

| What | Black | On `#F6F6F6` |
| --- | --- | --- |
| Line around buttons, fields, tabs and groups; dots of a grip | 37.4 % | `#9A9A9A` |
| Line around what the mouse is over, which is white | 33 % | `#ABABAB` on white |
| Line around the parts of a scroll bar | 29.7 % | `#ADADAD` |
| Line around grooves and menus | 21.1 % | `#C2C2C2` |
| Line around what is disabled | 17.1 % | `#B4B4B4` on `#D9D9D9` |
| Lines beside the groove of a scroll bar | 16.7 % | `#CDCDCD` |
| Groove of sliders and progress bars | 14.2 % | `#D3D3D3` |
| Around the dots of a grip | 13.8 % | `#D4D4D4` |
| Groove of a scroll bar | 11 % | `#DBDBDB` |
| Line around the menu bar | 7.3 % | `#E4E4E4` |

The window frame has shades of the accent instead: the color with its lightness and its
saturation multiplied by a factor. They fit the blue and the green, within 3 of 255.

| Shade of the accent | Factor | In blue |
| --- | --- | --- |
| Light edge of the frame | 1.56 | `#BACEE2` |
| Title bar, above | 1.1 | `#7291B1` |
| Title bar, below | 0.77 | `#526679` |
| Dark edge of the frame, and its sides below the title bar | 0.7 | `#4B5C6D` |

## Controls {#controls}

| State | A button |
| --- | --- |
| At rest | a line of 1 without the pixel in each corner; a faint shade below and at the right, 6 pixels deep |
| Under the mouse | white |
| Pressed or on | darker, with a shade above and at the left |
| With the focus | a line of black dots 3 inside the edge |
| Default button | a black line |
| Disabled | darker, without the clear line; gray text with a white copy below it |

Flat buttons, as in tool bars, show nothing of this until the mouse is over them. A drop-down
is flat and has two small triangles, one up and one down, behind a line. Check boxes and radio
buttons are nearly white with a light shadow above and at the left; the mark is black. A mixed
check box is gray and has the mark too. Text fields have only their line, and show the focus only
by their cursor.

Thumbs are as wide as their groove and flat, with a grip of dots in three rows; so is the
handle between two views. With nothing to scroll the thumb takes the whole bar. What is done in
a progress bar is a white box in a gray groove. The chosen tab has the color of the page and is
open to it, the others are darker and stand 2 pixels lower. The titles of columns are buttons;
the triangle in one points down when the smallest value is at the top.

Rows and items that are chosen are flat, in the accent; an item of a menu and the open title of
a menu bar have a darker line around them. The mark of an item stands in a box.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, controls, menus | `#F6F6F6` | `#3C3F41` |
| The same under the mouse; what is done in a progress bar | `#FFFFFF` | `#4A4E51` |
| Pressed, on, disabled; tabs that are not chosen | `#D9D9D9` | `#303335` |
| Lists, text fields | `#FFFFFF` | `#2B2B2B` |
| Disabled text fields | `#EEEBE7` | `#303335` |
| Text, marks | `#000000` | `#E6E6E6` |
| Disabled text | `#757575` | `#8C8C8C` |
| What is chosen, title bars | `#6484A4`, with white text | the same |
| Title bar without the focus | `#F6F6F6`, with text in `#A8A8A8` | `#3C3F41`, with lighter text |
| Tool tips | `#E6E6E6`, with black text | a little lighter than windows |

The accent of the system takes the place of the blue everywhere; the text on it is black or
white, whichever can be read.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use, rounded to
whole pixels; lines, scroll bars and window frames do not.

| Part | Size |
| --- | --- |
| Button | a line of the font, and 10 |
| Drop-down | a line of the font, and 12; the line 20 from its right edge |
| Text field | a line of the font, and 8 |
| Check box, radio button | 13; 12 in a menu |
| Slider | a groove of 15; the thumb 31 × 15 |
| Switch | 40 × 15 |
| Progress bar | 20 high |
| Tab | a line of the font, and 11 |
| Item of a menu | a line of the font, and 6 |
| Titles of columns | 25 |
| Triangle of a tree's row | 9 × 5 |
| Scroll bar | 15; the arrows 7 |
| Handle between two views | 7 |
| Window frame | 5 |
| Title bar | 21 with its two lines |
| Buttons of a window | 15 × 15, 2 apart, 3 from the upper and 5 from the right edge |

## Window frame {#frame}

The frame is the one Debian's window manager Metacity draws with the theme of the same name:
two black lines around a border of 3 pixels, which is light at the left and dark at the right and
below. The title bar has a gradient that gets darker downwards. Below it the border starts dark
and has got its light color 32 pixels further down. The title is in the middle, plain and white
with a soft shadow.

At the right end the buttons that minimize, maximize and close are darker squares with a light
line, through which the bar can be seen. Under the mouse a button is grayer and lighter, pressed
it is nearly black. What would do nothing is left out; floating windows have the button that
closes alone. Without the focus the frame has the color of the window and the line around the
content is missing. Windows without a title bar have the frame all around.

The frame and the upper 3 rows resize the window, by the corner within 20 pixels of it. There is
no shadow.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; all labels are plain. How a program or the user switches fonts is
described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **The source:** only the theme of Debian 3.1 was measured, version 0.2.36 of the engine with
  GTK 2.6.4, Metacity 2.8.8 and the font Bitstream Vera Sans. Ximian Desktop 2 itself and other
  releases may differ.
- **Dark variant:** Industrial has none, but its engine draws on dark windows too. The dark colors
  here are chosen; the lines on them follow the engine.
- **Accent:** the theme has one blue. Here the system's accent takes its place.
- **Default button:** the black line has a soft shadow around it in GTK. NewGUI gives a button no
  room outside its edge.
- **Chosen rows** are always in the accent. In GTK they are paler, `#B6C9CF`, while the list has no
  focus.
- **Focus of a list** is a line in the accent around it, because NewGUI does not draw one around the
  row. In GTK dots surround the row.
- **Focus of check boxes and radio buttons** is a dark line inside the box. GTK draws dots
  around the label.
- **Focus of a slider** is a line of dots in its thumb. GTK draws it around the whole slider.
- **Focus of a drop-down** is a line of dots right beside its edge. In GTK it surrounds the text.
- **Text of a drop-down** stands about a pixel above or below the middle. NewGUI places it like
  an item of a menu.
- **Spinners** have their buttons side by side, with NewGUI's signs. In GTK they are above each
  other, with arrows.
- **Sliders:** the part before the value is colored only if the program gives a color for it. GTK
  never colors it.
- **Titles of columns** have their shade only at the lower edge; in GTK each has it at the right
  too. NewGUI draws the row of titles in one piece.
- **Titles of groups** and the text of status bars have the color of other text. In GTK they are a
  grayish violet, `#4D4466`.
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
- **Window's menu:** Metacity shows the program's icon at the left end of the title bar, which
  opens it. NewGUI knows no button for it.
- **Switches** have no model in GTK 2: a slider with two places.
- **Links** are blue, violet once visited, and lighter in dark colors. The theme has no color
  for them.
- **Invalid text field** has a red line, `#B00020`, or `#FF8A8A` in dark colors. GTK has no color
  for it.

## Measuring again {#measuring}

`libindustriallook/tools/measure/` holds what the values were measured with: a container with 53
packages of Debian 3.1, `controls.py`, which shows GTK's controls and windows, `mouse.py`,
which moves the mouse, and the scripts that start them without a screen or a network. The packages
come from Debian's archive; `SHA256` has the checksum of each. Industrial and GTK are under
the GNU Lesser General Public License, Metacity is under the GNU General Public License. The
repository contains nothing of them.

```sh
cd libindustriallook/tools/measure
docker build -t industrial-measure .     # downloads the packages
./run.sh ~/measure > ~/measure.txt       # needs Python with Pillow
```

It takes about twenty seconds. The text shows the parts of the pictures the values were read
from, a character for each pixel, with the colors below; `names.txt` beside the pictures
has GTK's names of its colors and the sizes its controls ask for.
