# The look AgingGorilla

`libaginggorillalook` draws NewGUI's controls and window frames after
AgingGorilla, a theme of the window manager Metacity: a border in black and
gray, striped slate behind the title, and round golden buttons that hang down
from the bar. Its ID is `aginggorilla`, its display name "AgingGorilla". It
needs only the core drawing profile (conformance level C1), so it runs on every
backend of NewGUI.

**Typical operating system:** Linux and BSD with GNOME 2, whose window manager
Metacity is, such as Debian 3.1, in which it was measured. AgingGorilla is one
of the themes that come with Metacity, not the one GNOME starts with.

![NewGUI's gallery in the look AgingGorilla: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-aginggorilla-light.png)

The values below were measured in Debian 3.1, with Metacity 2.8.8 and the
default colors of GTK 2, from the pixels of its window frames: at rest, under
the mouse and pressed, with and without the focus, with a second accent and with
dark colors. The code is written from these numbers. It contains no code, theme
file, image or font of Metacity. The look is not made by those who made Metacity
or AgingGorilla, and differs from the original [in many places](#differences).

A theme of Metacity is about window frames and nothing else. All controls are
**designed here**, from the surfaces, lines and signs of these frames.

How to see the look in NewGUI's gallery, and why icons of buttons can be missing
with a plugin, is the same as for [the Yaru look](yaru-look.md#gallery); the
target is `libaginggorillalook_plugin`, the file `ngui-look-aginggorilla.so` and
the look `aginggorilla`.

## Surfaces {#surfaces}

| Surface | Color | Where |
| --- | --- | --- |
| Slate | rows of `#494D59` and `#515961` in turns | behind the title; here also what is chosen or on |
| Gold | `#FEB718` at the upper left to `#8E6500` at the lower right | the round buttons of a window; here also the arrows of drop-downs, check boxes, radio buttons, handles and progress bars |
| Border | `#D3D3D3` with a line of `#A9A9A9` above and at the left | around a window; here also splitters |
| Button | `#D3D3D3`, with an edge of `#FFFFFF` above and at the left and of `#A9A9A9` below and at the right | chosen here |

The round buttons are images in the original. Here each is drawn: a black
ellipse, and in it one with a straight gradient, whose direction and colors come
nearest to the measured pixels: 7 steps of 255 away on average, more at the rim,
which is darker in the original. The colors of the gradient are 1.055 and 0.59
times the accent `#F1AA11`. In what is not round it runs straight down, or to
the right in upright scroll bars.

A black line, one pixel wide, goes around each control. All corners are square.

## Controls {#controls}

| State | A button |
| --- | --- |
| At rest | light gray with a light and a dark edge, and a black label |
| Under the mouse | lighter |
| Pressed | darker, with its edges exchanged; the label stays where it is |
| Disabled | as at rest, with a gray label |
| On | the stripes of a title bar, with a white label |
| On, disabled | gray, with a light gray label |
| With the focus | a golden line inside the other one, darker on gray |
| Default button | a line twice as wide |

Flat buttons, as in tool bars, show nothing of this until the mouse is over
them.

A drop-down is a button with a round golden one at its end. Its sign is that of
the button that opens the menu of a window in the original. The handles of
sliders and switches are round buttons too; that of a switch stands over the
edges of its bar, as the originals do over the title bar. Whatever is golden
gets its gradient turned while it is held, and is gray when disabled.

Check boxes and radio buttons are white fields; on they are golden with a white
cross or dot. Text fields and lists are white boxes. With the focus a golden
line lies inside a text field; that of a list is golden itself. With nothing to
scroll only the gray lane of a scroll bar is left. The chosen tab is like a
title bar, the others are like buttons.

## Menus {#menus}

Menus and menu bars have the color of windows. The chosen item and an open title
of a menu bar have the stripes of a title bar, with white text. The mark of an
item is a cross in the color of its label.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, menus | `#DCDAD5` | `#3C3C3C` |
| Slate | `#494D59`, `#515961` | the same |
| Gold | `#F1AA11` | the same |
| Border of a window | `#A9A9A9`, `#D3D3D3` | the same |
| Lines | `#000000` | `#000000` |
| Outermost line of a window without the focus | `#DCDAD5` | `#3C3C3C` |
| Title; without the focus | `#FFFFFF`; `#BEBEBE` | the same |
| Text, signs on buttons | `#000000` | `#E6E6E6` |
| Button; its edges | `#D3D3D3`; `#FFFFFF`, `#A9A9A9` | `#555555`; `#747474`, `#3A3A3A` |
| Button under the mouse | `#E6E6E6` | `#646464` |
| Button pressed; its edges | `#BEBEBE`; `#8A8A8A`, `#E6E6E6` | `#444444`; `#303030`, `#5A5A5A` |
| Disabled text | `#74726E` | `#9A9A9A` |
| What is on but disabled, grooves | `#8E8E8E` | `#6E6E6E` |
| Lists, text fields | `#FFFFFF` | `#262626` |
| Lanes of scroll bars, progress bars that are not done | `#BEBEBE` | `#2A2A2A` |
| Around groups | `#A9A9A9` | `#6E6E6E` |
| Line of the focus | `#A9770C` | `#F1AA11` |

The slate, the gold and the colors of windows, borders and titles are measured,
in both variants. The others are chosen.

The accent of the system takes the place of the gold. The signs on it are white,
or black on a very light accent.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use,
rounded to whole pixels; lines, scroll bars and window frames do not.

| Part | Size | From |
| --- | --- | --- |
| Border of a window | 6 at the sides and below, 26 above with the title bar | measured |
| Black bar of the title | 16 high, with 12 rows of slate in a line of 2; 4 above the content | measured |
| Round buttons | 15 × 17, one every 17 pixels; the last ends 3 before the content's right end | measured |
| Their signs | 7 × 7, that which minimizes 7 × 9, with soft edges | measured |
| Title | begins 6 from the left, ends 4 before the buttons | chosen |
| Button, drop-down, text field | a line of the font, and 8 | chosen |
| Check box, radio button | 13; the cross 7 × 7, the dot 5 × 5 | chosen |
| Slider | the groove 5 high, the handle 15 × 17 | chosen |
| Switch | 34 × 17, its bar 13 high | chosen |
| Progress bar | 13 high | chosen |
| Tab | a line of the font, and 6, above the line of the page | chosen |
| Titles of columns | 18 | chosen |
| Scroll bar | 15 | chosen |
| Item of a menu | a line of the font, and 6; its label 18 from the left | chosen |

## Window frame {#frame}

From the outside there are a black line of three pixels, a gray one above and at
the left, and a light one of two pixels. At the right the black line is one
pixel wider and there is no gray one. The corners of the outermost line are
missing. Below the content lies a white line. The black bar with the slate
stands in the border, 4 pixels above the content; the round buttons reach from
it down to the content.

Without the focus the outermost line has the color of windows, the title is gray
and the signs are half as white. The rest stays. The mouse changes nothing.

The frame and the upper 3 rows of the title bar resize the window, by the corner
within 20 pixels of it. In the original this distance is between 15 and 25. The
rest of the title bar moves it. A window that cannot be resized has no button
that maximizes; the one beside it moves up, as in the original. Windows without
a title bar have the border all around. There is no shadow around the window.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; labels and titles are plain. How a program or the user switches fonts
is described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **Controls**, as said above: none of them has a model. Under GNOME 2 they are
  drawn by a theme of GTK.
- **The version:** only AgingGorilla as it comes with Metacity 2.8.8 was
  measured, with the default colors of GTK 2, one more accent and one set of
  dark colors.
- **The round buttons** are drawn, not images; their rim and the shadows in
  their signs are a little different.
- **Pressed buttons of a window** look the same in the original. Here their
  gradient is turned, so that one sees the click.
- **Accent:** the original is always golden. Here the gold follows the system's
  accent.
- **The button at the left**, which opens the menu of the window, is missing.
  NewGUI has no such button. The title begins further to the left instead.
- **A title that is too long** is cut off before the buttons in the original;
  here it ends in an ellipsis.
- **Focus of controls:** the theme has none. The line of the focus is chosen.
- **Pressed drop-downs:** only the round part changes, since NewGUI draws the
  label apart from it.
- **The arrow beside a color** stands on a plain button, since NewGUI draws it
  apart from drop-downs.
- **Sliders:** the part before the value is colored only if the program gives a
  color for it.
- **Progress bars** without a known end do not move: a look gets no course of
  time.
- **Bars in the cells of a list** have a pale tone of the accent, since NewGUI
  writes text over them.
- **Links** are blue, violet once visited, and lighter in dark colors. The theme
  has none.
- **Invalid text field** has a red line, `#B00020`, or `#FF8A8A` in dark colors.
  The theme has no color for it.

## Measuring again {#measuring}

`libaginggorillalook/tools/measure/` holds what the values were measured with: a
container with packages of Debian 3.1, `controls.py`, which opens windows and
takes the pictures, `mouse.py`, which moves the mouse and drags the edges, and
the scripts that start it all without a screen or a network. The packages come
from Debian's archive; `SHA256` has the checksum of each. Metacity and its
themes are under the GNU General Public License. The repository contains nothing
of them.

```sh
cd libaginggorillalook/tools/measure
docker build -t aginggorilla-measure .       # downloads the packages
./run.sh ~/measure > ~/measure.txt          # needs Python with Pillow
```

The text shows what a drag at each part of the frame did, position and size
before and after, that a click on a button works, the parts of the pictures the
values were read from, a character for each pixel, with the colors below, the
colors of the round buttons, and what the mouse and another accent change. The
pixels of window frames in the look's tests are from these pictures.
