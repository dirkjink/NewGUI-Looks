# The look Crux

`libcruxlook` draws NewGUI's controls and window frames after Crux, the theme of Eazel, the company
that made the first version of the file manager Nautilus: controls of brushed metal in black lines,
thumbs, sliders and progress bars in a blue-green, and a title bar whose color breaks into little
squares behind the title. Its ID is `crux`, its display name "Crux". It needs only the core drawing
profile (conformance level C1), so it runs on every backend of NewGUI.

**Typical operating system:** Linux with [GNOME](https://en.wikipedia.org/wiki/GNOME) 1.4 and
Nautilus, about 2001. It was measured in Debian 3.1, which has the theme for GTK 2 and Metacity.

![NewGUI's gallery in the look Crux: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-crux-light.png)

The values below were measured in Debian 3.1, from the pixels of a small program that shows
GTK's controls, menus and windows in every state: in the theme's own colors, with a green in
place of the blue-green, and with dark windows. The code is written from these numbers. It contains
no code, image or font of Crux, GTK or Metacity. The look is not made by those who made them, and
differs from the original [in many places](#differences).

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libcruxlook_plugin`,
the file `ngui-look-crux.so` and the look `crux`.

## Metal {#metal}

Every surface is a sheet of metal: a black line, inside it a light line above and at the left and a
dark one below and at the right, and between them a gray that gets darker downwards. The corners of
the black line are missing.

| Surface | Light line | From | To | Dark line |
| --- | --- | --- | --- | --- |
| Button at rest | `#FFFFFF`, then `#DDDDDD` | `#E6E6E6` | `#B3B3B3` | `#9B9B9B` |
| Under the mouse | `#FFFFFF`, then `#EEEEEE` | `#F7F7F7` | `#C4C4C4` | `#A7A7A7` |
| Pressed | `#F4F4F4`, then `#BBBBBB` | `#C3C3C3` | `#919191` | `#838383` |
| On | as pressed, with the light and the dark line exchanged | | | |
| Disabled | none | `#CECECE` | the same | none, and a line `#636363` in place of the black one |
| Title of a column | `#FFFFFF`, then `#DDDDDD` | `#E7E7E7` | `#B2B2B2` | `#9B9B9B` |

## Accent {#accent}

What is colored has tones of one color. A tone is a step between black (0), the color (1) and white
(2). The steps are the same for the blue-green and for a green, so the look calculates them for any
accent.

| Part | Lightest line | From | To | Darkest line |
| --- | --- | --- | --- | --- |
| Title bar | 1.41 | 1.21 | 0.7 | 0.51 |
| Progress bar | 1.31 | 1.08 | 0.52 | 0.35 |
| Thumb of a scroll bar | 1.34 | 1.09 | 0.83 | 0.54 |
| The same under the mouse | 1.8 | 1.53 | 1.1 | 0.72 |

Chosen rows of a list are flat. A chosen item of a menu is flat too, with three darker lines above
and two below.

## Controls {#controls}

The focus is a line in the accent around the control: around a button, which gets smaller by it, and
2 pixels wide around text fields, check boxes, radio buttons and thumbs of sliders. The default
button has a second black line. Flat buttons, as in tool bars, show nothing until the mouse is over
them. A drop-down is a button with a short groove and behind it two small triangles, one up and one
down.

Check boxes are little sheets of metal with a black check mark. Radio buttons are balls lit from the
upper left; the chosen one is a dent with a dark dot. Text fields are sunk into the window.

A slider is a tube with a shadow below it, the thumb a colored block around it. A scroll bar has two
rails with a dark groove between them, on which its buttons throw a shadow. The thumb has two dark
grooves across its middle. The buttons get darker across the bar, not along it. With nothing to
scroll the thumb takes all between the buttons, and the arrows stay black.

The chosen tab has the color of the page and is open to it; the others are darker and stand 2 pixels
lower. The titles of columns are sheets of metal; the triangle in one points down when the smallest
value is at the top. Groups have a dark line with a white one inside it. The bar between two views is
metal in two black lines with five dots in its middle.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, menus, tool tips | `#DDDDDD` | `#3C3C3C` |
| Lists, text fields | `#FFFFFF` | `#262626` |
| Text, marks | `#000000` | `#E6E6E6` |
| Disabled text | `#555555` | `#8C8C8C` |
| Lines | `#000000` | the same |
| What is chosen, thumbs, progress, title | `#508083` | the same |
| Text on it | white in menus and titles, black in lists | white |

The accent of the system takes the place of the blue-green everywhere; the text on it changes to
black or white where it could not be read.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use, rounded to
whole pixels; lines, scroll bars and window frames do not.

| Part | Size |
| --- | --- |
| Button, drop-down | a line of the font, and 8 |
| Text field | a line of the font, and 10 |
| Check box, radio button | 12, and 2 around it for the focus |
| Slider | a tube of 9; the thumb 16 × 11, and 2 around it for the focus |
| Switch | 40 × 19 |
| Progress bar | 20 high |
| Titles of columns | 22 |
| Triangle of a tree's row | 9 × 5 |
| Scroll bar | 15; its buttons 13 × 13 |
| Dots between two views | 10 in a column |
| Window frame | 5 at the left, 6 at the right and below |
| Title bar | 21 with its two lines |
| Buttons of a window | 13 × 13, 2 apart, 4 from the upper and 7 from the right edge |

## Window frame {#frame}

The frame has a black line outside and one at the content, which is twice as wide at the right and
below, and three colored lines between them. At the left they have the accent, at the right they are
metal; below, the accent goes a little over a third of the way and ends in two loose blocks.

The title is white and stands at the left on the accent. Behind it the colored part ends in stairs,
and little squares have come loose from it; the rest of the bar is metal. At the right end are the
buttons that minimize, maximize and close, light boxes with a black sign. They get lighter under the
mouse and darker when pressed. What would do nothing is left out. Without the focus grays take the
place of the accent, the metal is paler and the outer line is gray. Windows without a title bar have
the frame all around, in metal above.

The frame and the upper 3 rows of the title bar resize the window, by the corner within 20 pixels of
it. There is no shadow around the window.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; all labels and the title of the window are plain. How a program or the user switches
fonts is described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **The source:** only Debian 3.1 was measured, with the engine Crux 2.6.1, GTK 2.6.4, Metacity
  2.8.8 and the font Bitstream Vera Sans. The first version, for GTK 1 and the window manager
  Sawfish, can look different.
- **Dark variant:** the theme has none. Its engine draws most of its surfaces from pictures, which
  stay light on dark windows. The dark colors here are chosen: the metal is dark, white edges are
  much fainter, and marks are light.
- **Accent:** the theme has one blue-green, set in its own files. Here the system's accent
  takes its place.
- **Squares in the title bar:** the theme has a picture of them. Here they are drawn after a pattern
  of their own, a stair and three loose squares.
- **Window menu:** Metacity has a button at the left end, which opens the window's menu. NewGUI does
  not know it. Here the title begins there.
- **Signs of a window's buttons** are blurred in the theme. Here only some of their edges are.
- **Default button:** the second black line takes a pixel of the button, because NewGUI has no room
  around it. In GTK it lies outside, and the button is 2 pixels higher.
- **Pressed check boxes and radio buttons, and pressed buttons of a scroll bar** are darker. In the
  theme they stay as they are.
- **Check boxes and radio buttons under the mouse** get lighter alone. GTK colors the whole row with
  the label.
- **Focus of a slider** is around its thumb. GTK draws it around the whole slider.
- **Focus of a tab** is a line in the accent inside it. The theme marks none.
- **Focus of a list** is a line in the accent around it, because NewGUI does not draw one around the
  row.
- **Spinners** have two buttons side by side, with NewGUI's signs. In the theme they are above each
  other, with arrows.
- **Sliders:** the part before the value is colored only if the program gives a color for it. The
  theme never colors it.
- **Bar between two views:** NewGUI's is 7 pixels wide, so it lacks the outer two lines of the
  theme's, which has 9.
- **Chosen rows** always have the accent. In GTK they are gray, `#9C9A94`, while the list has no
  focus.
- **Text of chosen rows** is black like the theme's, but white in dark colors and on dark accents.
- **Titles of columns** do not get lighter under the mouse in NewGUI's lists: NewGUI does not tell
  the look that the mouse is over one.
- **Radio items of a menu** have a check mark like the others: NewGUI does not tell the look which
  of the two an item is.
- **Line between items of a menu** is NewGUI's.
- **Chosen text** has a pale tone of the accent behind it, because NewGUI keeps the color of the
  text.
- **Progress bars** without a known end do not move: a look gets no course of time.
- **Bars in the cells of a list** have a pale tone of the accent, since NewGUI writes text over
  them.
- **Status bars** have no line around them, and nothing in the corner by which one resizes the
  window. Here the frame alone does.
- **Switches** have no model in GTK 2: a button that lies in one half of a groove.
- **Links** are blue, violet once visited, and lighter in dark colors. They were not measured.
- **Invalid text field** has a red line, `#B00020`, or `#FF8A8A` in dark colors. The theme has no
  color for it.

## Measuring again {#measuring}

`libcruxlook/tools/measure/` holds what the values were measured with: a container with
packages of Debian 3.1, `controls.py`, which shows GTK's controls and windows, `mouse.py`,
which moves the mouse, and the scripts that start them without a screen or a network. The packages
come from Debian's archive; `SHA256` has the checksum of each. Crux and Metacity are under the GNU
General Public License, GTK is under the GNU Lesser General Public License. The repository contains
nothing of them.

```sh
cd libcruxlook/tools/measure
docker build -t crux-measure .        # downloads the packages
./run.sh ~/measure > ~/measure.txt    # needs Python with Pillow
```

The text shows the parts of the pictures the values were read from, a character for each pixel,
with the colors below; `names.txt` beside the pictures has GTK's names of its colors and the sizes
its controls ask for. Two runs differ in the smooth outer pixels of radio buttons and in whether
the number of a spinner is marked; no value was read there.
