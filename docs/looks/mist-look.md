# The look Mist

`libmistlook` draws NewGUI's controls and window frames after Mist, a theme that Ximian made in 2002
for GTK 2 and the window manager Metacity: flat controls in a light gray with one thin line around
them, no gradients, a small square as the mark of check boxes, and a plain title bar in a slate blue.
GNOME calls it "a minimalistic appearance". Its ID is `mist`, its display name "Mist". It needs only
the core drawing profile (conformance level C1), so it runs on every backend of NewGUI.

**Typical operating system:** Linux with [GNOME](https://en.wikipedia.org/wiki/GNOME) 2, which came
with it as one of its themes, such as Debian 3.1, in which it was measured.

![NewGUI's gallery in the look Mist: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-mist-light.png)

The values below were measured in Debian 3.1, from the pixels of a small program that shows
GTK's controls, menus and windows in every state: in the theme's own colors, with a green in
place of the blue, and with dark windows. The code is written from these numbers. It contains
no code, image or font of the theme, GTK or Metacity. The look is not made by those who made them,
and differs from the original [in many places](#differences).

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libmistlook_plugin`,
the file `ngui-look-mist.so` and the look `mist`.

## Shades {#shades}

Every box has two shades of its own color: the color with its lightness and its saturation
multiplied by a factor. The look calculates them in the same way, so that they fit any color. They
are within 1 of 255 of the pixels, for the grays, the blue, a green and dark windows. There are no
gradients.

| Shade | Factor | Of a control | Under the mouse | Pressed | Disabled | In the accent |
| --- | --- | --- | --- | --- | --- | --- |
| Color | 1 | `#EAEAEA` | `#F6F6F6` | `#CDCDCD` | `#DDDDDD` | `#4A5E7D` |
| Light line | 1.3 | `#FFFFFF` | `#FFFFFF` | `#FFFFFF` | `#FFFFFF` | `#5778AB` |
| Dark line | 0.7 | `#A4A4A4` | `#ACACAC` | `#909090` | `#9B9B9B` | `#394352` |

## Boxes {#boxes}

All lines are one pixel wide.

| Box | Above and at the left | Below and at the right | Where |
| --- | --- | --- | --- |
| Raised | light | dark | buttons, buttons of a spinner, titles of columns, tabs and their pages |
| Sunk | dark | light | what is pressed or on |
| Flat | dark | dark | text fields, lists, check boxes, sliders, scroll bars, progress bars, groups, menus, everything that is disabled |

## Controls {#controls}

| State | A button |
| --- | --- |
| At rest | a raised box |
| Under the mouse | the same, lighter |
| Pressed or on | a sunk box in the darker gray |
| With the focus | every other pixel of a line 2 from the edge is black |
| Default button | a black line around the raised box |
| Disabled | a flat box in its own gray, with gray text |

Flat buttons, as in tool bars, show nothing of this until the mouse is over them. A drop-down is a
button with a line and behind it a small triangle. The two buttons of a spinner are raised boxes and
stay so while they are held. Text fields show the focus only by their cursor.

A check box is a white square with a line around it; its mark is a smaller square in the accent, or
every other pixel of it when it is neither on nor off. It looks the same under the mouse, pressed and
disabled. A radio button is round, with a dot in the accent; its line follows the state. An item of a
menu that is marked has a box like that of a check box, also while it is chosen.

Sliders and scroll bars are flat boxes in the darker gray, and their thumbs boxes as wide as they
are. The thumb of a slider has a line across its middle, that of a scroll bar has none; both get
lighter under the mouse and stay so while they are held. With nothing to scroll the thumb takes the
whole bar, and the arrows stay black. A progress bar is a box in the accent within another in the
color of windows.

The chosen tab has the color of the page and is open to it, the others are darker and stand a pixel
lower. The titles of columns are buttons; the triangle in one points down when the smallest value is
at the top. The triangles of a tree have a black line and the color of the list inside.

A chosen item of a menu, the open title of a menu bar and the chosen rows of a list are flat in the
accent. The menu bar has a line below it. The handle between two views has three sunk dots.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, controls, menus, tool tips | `#EAEAEA` | `#3C3C3C` |
| Under the mouse | `#F6F6F6` | `#484848` |
| Pressed, on; bars; tabs that are not chosen | `#CDCDCD` | `#303030` |
| Disabled controls | `#DDDDDD` | `#363636` |
| Lists, text fields, check boxes | `#FFFFFF` | `#262626` |
| Text, arrows | `#000000` | `#E6E6E6` |
| Disabled text | `#888888` | the same |
| What is chosen, marks, progress, title | `#4A5E7D`, with white text | the same |

The accent of the system takes the place of the blue everywhere; the text on it is black or
white, whichever can be read.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use, rounded to
whole pixels; lines, scroll bars and window frames do not.

| Part | Size |
| --- | --- |
| Button | a line of the font, and 8 |
| Drop-down | a line of the font, and 10; its triangle 5 × 3 |
| Text field | a line of the font, and 6 |
| Check box | 9; the mark 5 |
| Radio button | 12; the dot 6 |
| Slider | 15 high; the thumb 31 × 15 |
| Switch | 40 × 15 |
| Progress bar | 20 high |
| Tab | a line of the font, and 9 |
| Item of a menu | a line of the font, and 4 |
| Titles of columns | 23 |
| Triangle of a tree's row | 9 × 5 |
| Scroll bar | 15; the arrows 7 × 4 |
| Dots between two views | 3 × 3, 4 apart |
| Title bar | 19 with its two lines |
| Window frame | 1 at the sides, 5 below |
| Buttons of a window | 17 × 17, 2 apart, 2 from the right edge; the signs 9 × 9 |

## Window frame {#frame}

A black line surrounds the window. The title bar of the active window is flat in the accent and lies
between two black lines. Its first row and column have a fifth of white over the accent, its last ones
a fifth of black. The title is plain, white and at the left. Below the content lies a bar of three
rows in the color of windows between two more black lines.

At the right end stand the signs that minimize, maximize and close, white. Under the mouse the bar
gets lighter behind a sign, by three tenths of white and over its whole height; pressed, the sign
turns gray instead. What would do nothing is left out; floating windows have the button that closes
alone. Without the focus the title bar and the bar below have the color of windows, without any line,
the title is black and the signs are gray. Windows without a title bar have the black line above
instead.

The black line at the sides, the bar below and the upper 3 rows of the title bar resize the window,
by the corner within 20 pixels of it; above the buttons only the black line does. There is no shadow
around the window.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; all labels and the title of the window are plain. How a program or the user switches
fonts is described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **The source:** only Debian 3.1 was measured, with GTK 2.6.4, Metacity 2.8.8, the engine Mist
  2.6.1, GNOME's themes 2.8.2 and the font Bitstream Vera Sans. Other releases can look different.
- **Dark variant:** the theme has none, but its engine draws on dark windows too. The dark colors
  here are chosen; the shades of them follow the engine.
- **Accent:** the theme has one blue. Here the system's accent takes its place.
- **Window menu:** Metacity has a triangle at the left end of the title bar, which opens the window's
  menu. NewGUI does not know it. Here the title begins there.
- **Default button:** the black line takes a pixel of the button, because NewGUI has no room around
  it. In GTK it lies outside, and the button is 2 pixels higher.
- **Drop-downs** follow GTK's option menus. Its newer combo boxes have a larger triangle, 9 × 5.
- **The dots of the focus in a drop-down** lie a pixel from its edge, nearer than in a button:
  NewGUI puts a bar into it that covers what is further inside.
- **Focus of a drop-down** surrounds its triangle too. In GTK it ends before the line.
- **Focus of check boxes and radio buttons** is dots around the sign. GTK draws them around the
  label.
- **Check boxes and radio buttons under the mouse:** GTK makes the whole row lighter, with the label.
  Here only the line of a radio button changes.
- **Focus of a slider** is a line of dots in its thumb. GTK draws it around the whole slider.
- **Chosen rows** are always in the accent. In GTK they are gray, `#CDCDCD`, while the list has no
  focus.
- **Focus of a list** is a line in the accent around it, because NewGUI does not draw one around the
  row. In GTK white dots surround the row.
- **Tabs** have their own line at each side. In GTK neighbors share one.
- **Thumb of a scroll bar:** at an end of the bar it shares a line with the button. In GTK each has
  its own.
- **Sliders:** the part before the value is colored only if the program gives a color for it. GTK
  never colors it.
- **Titles of columns** do not get lighter under the mouse: NewGUI does not tell the look that
  the mouse is over one.
- **Line between items of a menu** is NewGUI's.
- **Marks of a menu:** an item that can be marked but is not has no empty box, and radio items have
  the box of the others: NewGUI does not tell the look what an item is.
- **Chosen text** has a pale tone of the accent behind it, because NewGUI keeps the color of the
  text. In GTK the text turns white on the blue.
- **Progress bars** without a known end do not move: a look gets no course of time.
- **Bars in the cells of a list** have a pale tone of the accent, since NewGUI writes text over
  them.
- **Status bars** have no line above them, and no dots in the corner by which one resizes the
  window. Here the frame alone does.
- **Switches** have no model in GTK 2: a slider with two places.
- **Links** are blue, violet once visited, and lighter in dark colors. They were not measured.
- **Invalid text field** has a red line, `#B00020`, or `#FF8A8A` in dark colors. GTK has no color
  for it.

## Measuring again {#measuring}

`libmistlook/tools/measure/` holds what the values were measured with: a container with
packages of Debian 3.1, `controls.py`, which shows GTK's controls and windows, `mouse.py`,
which moves the mouse, and the scripts that start them without a screen or a network. The packages
come from Debian's archive; `SHA256` has the checksum of each. Mist and Metacity are under the GNU
General Public License, GTK is under the GNU Lesser General Public License. The repository contains
nothing of them.

```sh
cd libmistlook/tools/measure
docker build -t mist-measure .        # downloads the packages
./run.sh ~/measure > ~/measure.txt    # needs Python with Pillow
```

The text shows the parts of the pictures the values were read from, a character for each pixel,
with the colors below; `names.txt` beside the pictures has GTK's names of its colors and the sizes
its controls ask for. Most patterns in the look's tests are such parts. Two runs differ only in whether
the number of a spinner is marked; no value was read there.
