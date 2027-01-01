# The look Bluecurve

`libbluecurvelook` draws NewGUI's controls and window frames after Bluecurve, the theme of
Red Hat: light gray controls with a thin line and a white edge, slanting strokes on
everything one can pull, a blue title bar with fine stripes, and progress bars and menu items
that get lighter downwards. Its ID is `bluecurve`, its display name "Bluecurve". It needs only
the core drawing profile (conformance level C1), so it runs on every backend of NewGUI.

**Typical operating system:** Red Hat Linux 8 and 9 and
[the first releases of Fedora Core](https://en.wikipedia.org/wiki/Bluecurve). It gave GNOME
and KDE the same appearance.

![NewGUI's gallery in the look Bluecurve: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-bluecurve-light.png)

The values below were measured in Fedora Core 3, from the pixels of a small program that shows
GTK's controls, menus and windows in every state, once in the blue scheme and once in
"Tangerine", the orange one. The code is written from these numbers. It contains no code,
image or font of Red Hat. The name says what the look was measured from. The look is not made
by those who made Bluecurve, and differs from their theme [in many places](#differences).

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libbluecurvelook_plugin`,
the file `ngui-look-bluecurve.so` and the look `bluecurve`.

## Tones {#tones}

Nearly every line and gradient of Bluecurve is a tone of one of two colors, that of windows and
that of what is chosen. A tone is the color with its lightness and its saturation multiplied by
a factor; neither gets larger than 1. The factors were found in the blue scheme and give the
colors of the orange one too, within 2 of 255. The look calculates its tones in the same way, so
that any accent gets lines and gradients that fit it.

| Tone of the window's color | Factor | In light gray |
| --- | --- | --- |
| Line around buttons, tabs and thumbs | 0.4 | `#5C5C5C` |
| Line around fields, lists, menus and grooves; the strokes | 0.665 | `#999999` |
| Upper edge of a slider's groove | 0.77 | `#B1B1B1` |
| Grooves, and the dark part of etched lines | 0.85 | `#C4C4C4` |
| Lower and right edge of what is raised | 0.895 | `#CECECE` |
| The light part of etched lines | 1.065 | `#F5F5F5` |
| Upper and left edge of what is raised | 1.4 | `#FFFFFF` |

| Tone of the accent | Factor | In blue |
| --- | --- | --- |
| Line of a menu's chosen item, lower edge of a progress bar | 0.72 | `#3B4C71` |
| Upper end of the gradient | 0.92 | `#425D9B` |
| Lower edge of a chosen item, line of a progress bar | 1.052 | `#4468B8` |
| Lower end of the gradient in a menu | 1.18 | `#5376C3` |
| Upper edge of both, lower end of the gradient in a progress bar | 1.622 | `#98B2ED` |

## Controls {#controls}

| State | A button |
| --- | --- |
| At rest | a line of 1; inside it a white edge above and at the left, a darker one below and at the right |
| Under the mouse | a lighter surface |
| Pressed or on | a darker surface, the two edges exchanged |
| With the focus | a line of dots 3 inside the edge |
| Default button | a black line |
| Disabled | a lighter surface; gray text with a white copy below it |

Flat buttons, as in tool bars, show nothing of this until the mouse is over them. A drop-down is
a button with an arrow above a short bar, behind an etched line. Check boxes and radio buttons
are white with a shadow above and at the left, their mark has the accent. Text fields have such
a shadow too, and show the focus only by their cursor.

The thumbs of sliders and scroll bars are raised, with three slanting strokes in the middle; the
handle between two views has five. With nothing to scroll the thumb takes the whole bar. The
chosen tab has the color of the page and is open to it, the others are darker and stand a pixel
lower. The titles of columns are buttons.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, controls, menus | `#E6E6E6` | `#3C3C3C` |
| The same under the mouse | `#F5F5F5` | `#4B4B4B` |
| Pressed, on; tabs that are not chosen | `#CCCCCC` | `#2C2C2C` |
| Disabled buttons | `#EEEEEE` | `#363636` |
| Lists, text fields, check boxes | `#FFFFFF` | `#1E1E1E` |
| Disabled text fields | `#F0F0F0` | `#2A2A2A` |
| Text | `#000000` | `#FFFFFF` |
| Disabled text | `#777777` | `#8C8C8C` |
| Arrows | `#2F2F2F`, black under the mouse | `#D8D8D8`, white under the mouse |
| What is chosen, title bars, progress | `#4464AC`, with white text | the same |
| Title bar without the focus | `#D9D9D9`, with text in `#939393` | `#383838`, with text in `#8C8C8C` |
| Tool tips | `#FFFFBF`, with black text | the same |

The accent of the system takes the place of the blue everywhere, as in Red Hat's own schemes
from "Grape" to "Tangerine"; the text on it is black or white, whichever can be read.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use, rounded to
whole pixels; lines, scroll bars and window frames do not.

| Part | Size |
| --- | --- |
| Button | a line of the font, and 10 |
| Drop-down | a line of the font, and 12; the sign 21 wide |
| Text field | a line of the font, and 8 |
| Check box, radio button | 13 |
| Slider | a groove of 5; the thumb 31 × 15 |
| Switch | 34 × 15 |
| Progress bar | 20 high |
| Item of a menu | a line of the font, and 8 |
| Titles of columns | 25 |
| Triangle of a tree's row | 11 × 7 |
| Scroll bar | 15; the arrows 7 |
| Window frame | 5 |
| Title bar | 20 with its two lines |
| Buttons of a window | 16 × 14, 2 apart, 3 from the upper and 4 from the right edge |

## Window frame {#frame}

The frame is the one Red Hat's window manager Metacity draws with the theme of the same name: a
black line with round corners around 4 pixels in the window's color. The title bar of the active
window has the accent under a light veil that is strongest at the top and at the bottom. Over it
lie stripes, a dark pixel and a light one in every five, which move a pixel to the left in each
row; they are strongest at both ends of the bar and fade out towards the middle, where the title
is, plain and white.

At the right end the buttons that minimize, maximize and close stand on a pale surface behind a
dark line. Pressed, a button is darker. What would do nothing is left out; floating windows have
the button that closes alone. Without the focus the bar is gray and has no stripes. Windows
without a title bar have the frame all around.

The frame and the upper 3 rows resize the window, by the corner within 20 pixels of it. There is
no shadow.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; all labels are plain. How a program or the user switches fonts is
described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **The source:** only the theme of Fedora Core 3 was measured, version 0.117 with GTK 2.4.13,
  Metacity 2.8.6 and the font Bitstream Vera Sans. Other releases may differ.
- **KDE:** Bluecurve has a style and a window frame for KDE too, with a darker blue. They were
  not measured.
- **Dark variant:** Bluecurve has none; with dark colors its engine draws glaring white edges. The
  dark colors here are chosen, their lines and edges are the same tones as in light gray.
- **Accent:** it takes the place of the blue, as in Red Hat's other schemes. Those also give
  windows a warmer or colder gray; here it stays the same.
- **Chosen rows** are always in the accent. In GTK the blue is paler, `#5E7AB7`, while the list
  has no focus.
- **Focus of a list** is a line in the accent around it, because NewGUI does not draw one around the
  row. In GTK the list has no such line.
- **Focus of check boxes and radio buttons** is a line in the accent inside the box. GTK draws
  dots around the label.
- **Focus of a slider** is a line of dots in its thumb. GTK draws it around the whole slider.
- **Text of a drop-down** stands about a pixel above or below the middle. NewGUI places it like
  an item of a menu.
- **Spinners** have their buttons side by side, with NewGUI's signs. In GTK they are above each
  other, with arrows.
- **Sliders:** the part before the value is colored only if the program gives a color for it. GTK
  never colors it.
- **Line between items of a menu** is NewGUI's.
- **Radio items of a menu** have a check mark like the others: NewGUI does not tell the look which
  of the two an item is.
- **Chosen text** has a pale tone of the accent behind it, because NewGUI keeps the color of the
  text. In GTK the text turns white on the blue.
- **Progress bars** without a known end do not move: a look gets no course of time.
- **Status bars** have no line above them, and no slanting lines in the corner by which one resizes
  the window. Here the frame alone does.
- **Window's menu:** Metacity has a button at the left end of the title bar, which opens it. NewGUI
  knows no button for it; the stripes reach to the left edge.
- **Buttons of a window** do not get lighter under the mouse: NewGUI does not tell the look where
  the mouse is.
- **Switches** have no model in GTK 2: a slider with two places.
- **Links** have the blue and the violet of KDE's color scheme "Bluecurve", and are lighter in
  dark colors. GTK 2.4 has no color for them.
- **Invalid text field** has a red line, `#B00020`, or `#FF8A8A` in dark colors. GTK has no color
  for it.

## Measuring again {#measuring}

`libbluecurvelook/tools/measure/` holds what the values were measured with: a container with 48
packages of Fedora Core 3, `controls.py`, which shows GTK's controls and windows, `mouse.py`,
which moves the mouse, and the scripts that start them without a screen or a network. The packages
come from Fedora's archive; `SHA256` has the checksum of each. Bluecurve and Metacity are under
the GNU General Public License, GTK under the GNU Lesser General Public License. The repository
contains nothing of them.

```sh
cd libbluecurvelook/tools/measure
docker build -t bluecurve-measure .      # less than a minute, downloads about 60 MB
./run.sh ~/measure > ~/measure.txt       # needs Python with Pillow
```

It takes about twenty seconds. The text shows the parts of the pictures the values were read
from, a character for each pixel, with the colors below; `names.txt` beside the pictures
has GTK's names of its colors and the sizes its controls ask for.
