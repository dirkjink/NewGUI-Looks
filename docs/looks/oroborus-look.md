# The look Oroborus

`liboroboruslook` draws NewGUI's controls and window frames after Oroborus, a
small window manager for the X Window System, in its theme pillage: title bars
of silver, a blue field with round ends behind the title, and round buttons that
turn blue when they are pressed. Its ID is `oroborus`, its display name
"Oroborus". It needs only the core drawing profile (conformance level C1), so it
runs on every backend of NewGUI.

**Typical operating system:** Linux and BSD with the window manager Oroborus
instead of a desktop, such as Debian 3.1, in which it was measured.

![NewGUI's gallery in the look Oroborus: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-oroborus-light.png)

The values below were measured in Debian 3.1, with Oroborus 2.0.13 as it starts
there, from the pixels of its window frames: at rest, under the mouse and
pressed, with and without the focus. The code is written from these numbers. It
contains no code, theme, image or font of Oroborus. The look is not made by
those who made Oroborus, and differs from it [in many places](#differences).

Oroborus draws nothing but window frames; it has not even a menu. All controls
and menus are **designed here**, from the surfaces, lines and signs of the
frame.

How to see the look in NewGUI's gallery, and why icons of buttons can be missing
with a plugin, is the same as for [the Yaru look](yaru-look.md#gallery); the
target is `liboroboruslook_plugin`, the file `ngui-look-oroborus.so` and the
look `oroborus`.

## Surfaces {#surfaces}

The surfaces look round, as if light fell on them from above. Each gets from its
first color to a light one, and from another place on to a dark one:

| Surface | First row | Light | Until | Last row | Where |
| --- | --- | --- | --- | --- | --- |
| Silver | `#E5E5E5` | `#FDFDFD` at 0.25 | 0.5 | `#929292` | title bars; here also buttons, menu bars, titles of columns, tabs, handles of scroll bars |
| Button of a window | `#F6F6F6` | `#EAEAEA` at 0.4 | `#C0C0C0` at 0.72 | `#6C6C6C` | the round buttons; here also handles of sliders and switches, buttons of scroll bars |
| Blue | `#6073A1` | `#798BC0` at 0.1 | `#5F6996` at 0.3 | `#282C57` | behind the title of the active window; here also what is chosen or on, progress bars |
| Gray | `#808080` | `#9C9C9C` at 0.1 | `#7C7C7C` at 0.3 | `#424242` | behind the title of the other windows; here also grooves, what is on but disabled |
| Pressed | `#2E344B` | `#56628D` at 0.5 | `#8E96B3` at 0.75 | `#B0B5C9` | pressed buttons: blue, light below |

On upright scroll bars and sliders the surfaces get darker to the right. A black
line, one pixel wide, goes around each control, as it goes around the window and
its content.

## Controls {#controls}

| State | A button |
| --- | --- |
| At rest, under the mouse | silver with round ends, with a black label |
| Disabled | the same, with a gray label |
| Pressed | the pressed blue, with a white label that stays where it is |
| On | blue, with a white label |
| On, disabled | gray, with a light gray label |
| With the focus | a line inside the other one, blue on silver and white on blue |
| Default button | a line twice as wide |

Flat buttons, as in tool bars, show nothing of this until the mouse is over
them.

Progress bars look like the field behind the title: blue as far as they have
come, gray after that. Check boxes and radio buttons are white fields; on they
are blue with a white cross or dot. Text fields and lists are white boxes. With
the focus a blue line lies inside a text field; that of a list is blue itself.
With nothing to scroll only the light gray lane of a scroll bar is left. Tabs
have round corners away from their page. Splitters are strips of silver between
two lines, like the edge of a window.

Menus are flat and a little lighter than windows. The chosen item is blue; the
mark of an item is a cross in the color of its label.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows | `#E5E5E5` | `#2B2B2B` |
| Menus | `#F6F6F6` | `#363636` |
| Silver, first, light and last | `#E5E5E5`, `#FDFDFD`, `#929292` | `#505050`, `#606060`, `#2E2E2E` |
| Edge of a window, from the outside | `#F0F0F0`, `#D7D7D7`, `#919191` | `#5A5A5A`, `#464646`, `#2E2E2E` |
| Lines | `#000000` | `#000000` |
| Text, signs | `#000000` | `#F0F0F0` |
| Title without the focus | `#C0C0C0` | `#C0C0C0` |
| Disabled text | `#7A7A7A` | `#9A9A9A` |
| Lists, text fields | `#FFFFFF` | `#1A1A1A` |
| Lanes of scroll bars | `#D7D7D7` | `#1E1E1E` |
| Around groups | `#9F9F9F` | `#5A5A5A` |
| Line of the focus | `#56628D` | `#798BC0` |

The blues are the same in both. The silver, the edge and the titles are measured
in the light colors, all others are chosen.

The accent of the system takes the place of `#56628D`, a color near the middle
of the blue. The other blues are as far from it as measured. Text on a light one
is black.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use,
rounded to whole pixels; lines, scroll bars and window frames do not.

| Part | Size | From |
| --- | --- | --- |
| Title bar | 17, between two lines | measured |
| Edge of a window at the sides and below | 3, between two lines | measured |
| Buttons of a window | 11 × 11, three pixels from each other; the signs 5 × 5 | measured |
| Field behind the title | 13 high; it begins 42 pixels from the left end of the content and ends 3 before the right one | measured |
| Button, drop-down, text field | a line of the font, and 8 | chosen |
| Check box, radio button | 13; the cross 7 × 7, the dot 5 × 5 | chosen |
| Slider | the groove 5 high, the handle 15 × 15 | chosen |
| Switch | 32 × 15 | chosen |
| Progress bar | 13 high, as the field behind the title | chosen |
| Tab | a line of the font, and 6, above the line of the page | chosen |
| Titles of columns | 18 | chosen |
| Scroll bar | 15 | chosen |
| Item of a menu | a line of the font, and 6; its label 18 from the left | chosen |

## Window frame {#frame}

At the left end of the title bar are three round buttons: the cross closes, the
arrow minimizes, the box maximizes. They are set into the silver, with a shadow
above and a light below. A pressed one is blue behind its black sign. Without
the focus they look the same, and the mouse alone changes nothing.

The rest of the bar has the field behind the title. It is blue in the active
window and gray in the others, with round ends that get darker. The title is
plain and stands in the middle of the field.

The four corners resize the window in both directions; the one at the lower
right reaches eleven pixels along both edges. All other parts of the edge move
the window, as the title bar does. A window that cannot be resized looks the
same, but has no button that maximizes. Windows without a title bar have the
edge on all four sides. There is no shadow around the window.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; labels and titles are plain. How a program or the user switches fonts
is described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **Controls and menus**, as said above: none of them has a model.
- **The theme:** only pillage was measured. Eleven others come with Oroborus;
  they look different.
- **The font:** Oroborus writes titles in Lucida at 12 pixels. Here it is the
  font of the program. A title that is too long is cut in the original where its
  room ends; here it ends in an ellipsis.
- **The round buttons and the ends of the field** are drawn with circles,
  ellipses and gradients. They come close to the pixels of the original, but are
  not the same: those of a button are about 22 steps of 255 off on average. The
  surfaces are gradients of four colors and up to 12 steps off.
- **The corner at the lower right** is cut off in the original by a line across
  the content, with a small dark triangle in it. A look cannot draw over the
  content, so the corner is missing here; it resizes all the same.
- **A window that cannot be resized** has no button that maximizes here. In the
  original all buttons stay.
- **A maximized window** was not measured: the button changed nothing in the
  container.
- **Double clicks on the title bar** roll the window up in the original. NewGUI
  does not know this.
- **Focus of controls:** the theme has none. The line of the focus is chosen.
- **Dark variant:** the theme has none. The dark colors here are chosen; the
  blues stay.
- **Accent:** the theme has fixed images. Here the blue follows the system's
  accent.
- **Pressed drop-downs:** only the part with the arrow turns blue, since NewGUI
  writes the label in the color of the menu's items.
- **Sliders:** the part before the value is colored only if the program gives a
  color for it.
- **Progress bars** without a known end do not move: a look gets no course of
  time.
- **Bars in the cells of a list** have a pale tone of the color of progress
  bars, since NewGUI writes text over them.
- **Links** are blue, violet once visited, and lighter in dark colors. The theme
  has none.
- **Invalid text field** has a red line, `#B00020`, or `#FF8A8A` in dark colors.
  The theme has no color for it.

## Measuring again {#measuring}

`liboroboruslook/tools/measure/` holds what the values were measured with: a
container with packages of Debian 3.1, `controls.py`, which opens windows, moves
the mouse, drags the edges and takes the pictures, and the scripts that start it
without a screen or a network. The packages come from Debian's archive; `SHA256`
has the checksum of each. Oroborus is under the GNU General Public License. The
repository contains nothing of it.

```sh
cd liboroboruslook/tools/measure
docker build -t oroborus-measure .           # downloads the packages
./run.sh ~/measure > ~/measure.txt          # needs Python with Pillow
```

The text shows what a drag at each part of the edge did, position and size
before and after, and the parts of the pictures the values were read from, a
character for each pixel, with the colors below. The pixels of window frames in
the look's tests are from these pictures.
