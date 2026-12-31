# The look Grand Canyon

`libgrandcanyonlook` draws NewGUI's controls and window frames after Grand
Canyon, a theme of GNOME 2 for GTK and the window manager Metacity: round
sand-colored surfaces with a spot of light in their corner, a dusty rose for
what is under the mouse, on or chosen, and a title bar of rose glass with
streaks of light and round buttons in it. Its ID is `grand-canyon`, its display
name "Grand Canyon". It needs only the core drawing profile (conformance level
C1), so it runs on every backend of NewGUI.

**Typical operating system:** Linux and BSD with GNOME 2, such as Debian 3.1, in
which it was measured. The theme is one of those in the package `gnome-themes`,
not the one GNOME starts with.

![NewGUI's gallery in the look Grand Canyon: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-grand-canyon-light.png)

The values below were measured in Debian 3.1, from the pixels of a small program
that shows GTK's controls, menus and windows in every state. The code is written
from these numbers. It contains no code, theme file, image or font of the theme,
GTK or Metacity. The look is not made by those who made them, and differs from
the original [in many places](#differences).

GNOME's Grand Canyon joins a theme for GTK of that name with the window frame of
the theme Smokey, which Metacity colors with GTK's color for what is chosen.
Here the frame is a part of the look.

How to see the look in NewGUI's gallery, and why icons of buttons can be missing
with a plugin, is the same as for [the Yaru look](yaru-look.md#gallery); the
target is `libgrandcanyonlook_plugin`, the file `ngui-look-grand-canyon.so` and
the look `grand-canyon`.

## Surfaces {#surfaces}

In the original the surfaces of controls are images. Here each is made of rings,
one inside the other, with the colors of the image's rims:

| Part, from the edge inwards | Sand | Rose |
| --- | --- | --- |
| Line above and at the left | `#B0AB8F` | `#756352` |
| Rings above and at the left | `#DCD7BB`, `#E7E3CC`, `#E3DEC4` | `#C6AB91`, `#D8C2AD`, `#D1B8A0` |
| Middle | `#E1DCC2` | `#CFB69E` |
| Line below and at the right | `#BAB598` | `#8C745D` |
| Rings below and at the right | `#E6E2C9`, `#EFECDC`, `#ECE9D5`, `#E8E4CD`, `#E3DEC4` | `#D7BFA8`, `#E6D6C7`, `#E1CDBA`, `#DAC4AF`, `#D1B8A0` |
| Spot of light, 2 × 2, and around it | `#FAF9F5`, `#EFECDA` | `#F7F3F0`, `#E5D4C4` |

The corners are round, with a radius of 6 pixels; small square surfaces are
disks. What is disabled has no surface, only an outline: `#A39990`, with
`#DDD4CC` inside it below and at the right.

Sliders, scroll bars and progress bars lie in lanes without a line: a greenish
shadow, `#D1D49B`, along the upper or left edge, which gets lost toward the end,
and a pale yellow light, `#F4F4D9`, along the other edge, which begins before
the middle.

## Controls {#controls}

| State | A button |
| --- | --- |
| At rest | sand, with a black label |
| Under the mouse, pressed or on | rose; the label stays where it is |
| Disabled | an outline, with a gray label over a white copy of it |
| With the focus | every other pixel of a line 3 from the edge is black |
| Default button | a line twice as wide |

Flat buttons, as in tool bars, show nothing of this until the mouse is over
them. A drop-down is a button with two small triangles at its end, one up and
one down, which stay black when it is disabled.

Check boxes and radio buttons are both disks: sand when they are off, rose with
a black tick or star when they are on. Neither the mouse nor disabling changes
them. Text fields and lists are white and sunk, with a black line inside the
gray one above and at the left; a text field looks the same with the focus. The
small buttons beside a number are flat, with a plus and a minus.

The handles of sliders and scroll bars, the buttons of scroll bars and the part
of a progress bar that is done are sand in their lanes; under the mouse they are
rose. With nothing to scroll the handle takes all the room between the buttons.
A disabled slider is the outline of its handle, without a lane.

The chosen tab is rose and stands 2 pixels above the others, which are sand. All
get lost in the color of windows toward their page. Neighbors share a line. The
page below has round lower corners. The triangle in the title of a column points
down when the smallest value is at the top.

## Menus {#menus}

Menus and menu bars have the color of windows, and a light and a dark edge. The
chosen item and an open title of a menu bar are rose, and their text stays
black. An item that is on has the check box of the look before its label.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, menus, tool tips | `#EEEEE0` | `#3A3934` |
| Text, signs on buttons | `#000000` | `#E8E6DC` |
| Disabled text | `#BAB598` | `#8C897A` |
| Lists, text fields | `#FFFFFF` | `#272622` |
| Chosen rows | `#D8C2AD` | the same |
| Edges, light | `#FFFFFF` | `#5A584E` |
| Edges, dark | `#B5B58F`, `#000000` | `#5C5A4A`, `#181814` |
| Outlines | `#A39990`, `#DDD4CC` | `#6A645D`, `#47443F` |
| Lanes: shadow, light | `#D1D49B`, `#F4F4D9` | `#24241B`, `#4E4D3C` |
| Sand | as above | 36 percent as bright |
| Rose, title bar | as above | 52 percent as bright |
| Lines around both | as above | 20 percent as bright |
| Line around a window | `#AD9B8A` | `#594F46` |
| Title; without the focus | `#000000`; `#6C6156` | `#E8E6DC`; `#B9B0A5` |

The light colors are measured, the dark ones are chosen.

The accent of the system takes the place of `#D8C2AD`. Every rose color, that of
the title bar too, then gets the tone of the accent and keeps its brightness, so
that the text on it can be read as well as before. Sand stays sand.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use,
rounded to whole pixels; lines, scroll bars and window frames do not.

| Part | Size |
| --- | --- |
| Button | a line of the font, and 10 |
| Drop-down | a line of the font, and 12 |
| Text field | a line of the font, and 8 |
| Check box, radio button | 13; the tick 6 × 7, the star 9 × 9 |
| Slider | 16 high; the handle 31 × 14 |
| Switch | 36 × 16 |
| Progress bar | 20 high; what is done 2 inside it |
| Tab | a line of the font, and 7 with the line of the page |
| Item of a menu | a line of the font, and 6; its label 22 from the left |
| Titles of columns | 25 |
| Scroll bar | 16; its buttons and its handle 14 wide |
| Knobs between two views | up to seven, 3 × 3, one every 5 pixels |
| Title bar | 19 with the line around the window |
| Window frame | 3 at the sides and below |
| Round buttons of a window | 14 × 15, one every 18 pixels |

The size of switches is chosen, all others are measured.

## Window frame {#frame}

A line surrounds the window. Inside it the frame has the color of windows, two
pixels wide. The title bar gets darker over its upper seven rows, from `#F4EDE7`
to `#98897A`, and lighter again over the others, from `#A08F81` to `#DAC5B2`.
Streaks of light lie over it, one every 12 pixels, each 10 wide and leaning by 4
pixels to the right. At the left end nothing is to be seen of them; they are
strongest between the middle and the buttons, where they add an eighth of white.

The buttons are disks of the same glass: the upper half of the rim is darker and
the lower one lighter than the bar. Their signs are black: a cross, a ring that
maximizes and a small dot that minimizes. The mouse changes nothing; pressed,
the whole disk gets darker. A window that cannot be resized has no button that
maximizes, and the one beside it moves up; one that can only be closed has the
cross alone. All that is as in the original. Without the focus only the title
changes, from black to a dark brown.

The frame and the upper 3 rows of the title bar resize the window, by the corner
within 20 pixels of it. The rest of the title bar moves it. Windows without a
title bar have the frame all around. There is no shadow around the window.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; labels and titles are plain. How a program or the user switches fonts
is described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **The version:** only Debian 3.1 was measured, with GTK 2.6.4, Metacity 2.8.8,
  GNOME's themes 2.8.2 and the font Bitstream Vera Sans. Other releases can look
  different.
- **Surfaces** are rings and gradients, not images. The pixels at round corners
  differ a little, and lanes and streaks are more even than in the images.
- **Dark variant:** the theme has none; its images stay light in dark windows.
  The dark colors are chosen.
- **Accent:** the images of the controls always have their rose. Only the window
  frame and chosen rows follow GTK's color for what is chosen. Here all rose
  surfaces follow the system's accent.
- **Brightness of the title bar:** in the original it gets lighter and darker
  with that color. Here it stays as it is with the theme's own rose.
- **The button at the left**, which opens the menu of the window, is missing.
  NewGUI has no such button. The title begins further to the left instead.
- **A title that is too long** ends in an ellipsis.
- **The upper corners** of the frame resize the window. A drag there did nothing
  in the original.
- **Drop-downs** follow GTK's option menus. Its newer combo boxes have one
  triangle behind a line.
- **Buttons of a spinner** lie beside the text field in the edges of the other
  controls. In GTK they share a frame of another tone, a bluish gray, with it.
- **Buttons that are disabled and on** have a trace of rose inside their
  outline. The theme was not measured in this state.
- **Check boxes that are neither on nor off** are rose disks with a bar. GTK
  draws them in its default style, as white squares.
- **Disabled scroll bars** and **tabs at the sides** are drawn like the others.
  The theme has no images for them, and GTK draws them in its default style.
- **Buttons of a scroll bar** are rose while they are held. In GTK they turn
  back to sand.
- **The white copy below disabled text** is missing in dark windows and beside
  an icon.
- **Focus of check boxes and radio buttons** is dots inside them. GTK draws the
  dots around the label.
- **Focus of a list** is a line in the accent around it, because NewGUI does not
  draw one around the row. In GTK dots surround the row.
- **A chosen row** keeps the accent when its list has no focus. In GTK it gets
  the color of windows.
- **Chosen text** has a pale tone of the accent behind it, because NewGUI keeps
  the color of the text.
- **Radio items of a menu** have the tick of the others: NewGUI does not tell
  the look what an item is.
- **Sliders:** the part before the value is colored only if the program gives a
  color for it. GTK never colors it.
- **Progress bars** without a known end do not move: a look gets no course of
  time. A color the program gives tints the bar.
- **Bars in the cells of a list** have a pale tone of the accent, since NewGUI
  writes text over them.
- **Switches** have no model in GTK 2: a lane, rose where it is on, with a
  handle of sand.
- **Links** are blue, violet once visited, and lighter in dark colors. They were
  not measured.
- **Invalid text field** has a red line, `#B00020`, or `#FF8A8A` in dark colors.
  GTK has no color for it.

## Measuring again {#measuring}

`libgrandcanyonlook/tools/measure/` holds what the values were measured with: a
container with packages of Debian 3.1, `controls.py` and `frames.py`, which show
GTK's controls and windows and take the pictures, `mouse.py`, which moves the
mouse and drags the edges, and the scripts that start it all without a screen or
a network. The packages come from Debian's archive; `SHA256` has the checksum of
each. The theme and Metacity are under the GNU General Public License, GTK is
under the GNU Lesser General Public License. The repository contains nothing of
them.

```sh
cd libgrandcanyonlook/tools/measure
docker build -t grand-canyon-measure .  # downloads the packages
./run.sh ~/measure > ~/measure.txt      # needs Python with Pillow
```

The text shows what a drag at each part of the frame did, position and size
before and after, then the parts of the pictures the values were read from, a
character for each pixel, with the colors below, and the colors along the
surfaces. `names.txt` beside the pictures has the sizes GTK's controls ask for.
The pixels in the look's tests are from these pictures.
