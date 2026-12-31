# The look Ocean Dream

`liboceandreamlook` draws NewGUI's controls and window frames after Ocean Dream,
a theme of GNOME 2 for GTK and the window manager Metacity: sand-colored
surfaces with fine light and dark edges, a blue for what is chosen, and a title
bar like a beach, on whose sand the title stands and whose waves reach into a
blue sea. Its ID is `ocean-dream`, its display name "Ocean Dream". It needs only
the core drawing profile (conformance level C1), so it runs on every backend of
NewGUI.

**Typical operating system:** Linux and BSD with GNOME 2, such as Debian 3.1, in
which it was measured. The theme is one of those in the package `gnome-themes`,
not the one GNOME starts with.

![NewGUI's gallery in the look Ocean Dream: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-ocean-dream-light.png)

Ocean Dream joins two themes: LighthouseBlue for the controls and Sandwish for
the window frames. The values below were measured in Debian 3.1, from the pixels
of a small program that shows GTK's controls, menus and windows in every state.
The code is written from these numbers. It contains no code, theme file, image
or font of the themes, GTK or Metacity. The look is not made by those who made
them, and differs from the original [in many places](#differences).

How to see the look in NewGUI's gallery, and why icons of buttons can be missing
with a plugin, is the same as for [the Yaru look](yaru-look.md#gallery); the
target is `liboceandreamlook_plugin`, the file `ngui-look-ocean-dream.so` and
the look `ocean-dream`.

## Edges {#edges}

Nearly every part is a box in one color with a line around it, one pixel wide,
whose four corner pixels are missing. Inside the line lies a light edge above
and at the left and a darker one below and at the right. What is pressed, on or
meant to be written in has the two edges the other way round.

| Part | Line | Light edge | Dark edge |
| --- | --- | --- | --- |
| Buttons, drop-downs, titles of columns, tabs | `#5B5B50` | `#FFFFFF` | `#CACAB7` |
| Handles and arrows of scroll bars, handles of sliders | `#676751` | `#FFFFFF` | `#B5B58F`; under the mouse `#A2A28A` |
| Text fields, lists, buttons of a spinner | `#ADAD86` | `#FFFFFF` | `#DCDCC3` |
| Check boxes, radio buttons | none | `#FFFFFF` | `#A2A28A`; under the mouse `#E7E774` |
| Lanes of scroll bars, sliders and progress bars | `#676751` | none | none |
| Groups | `#9B9B83` | none | none |

## Controls {#controls}

| State | A button |
| --- | --- |
| At rest | `#DDDDD0`, with a black label |
| Under the mouse | `#FFFFF0` |
| Pressed or on | `#CCCCC0`, sunken; the label stays where it is |
| Disabled | `#D6D6D6`, with a gray label that has a white copy one pixel below and to the right |
| With the focus | black dots, every other pixel of a line 3 from the edge |
| Default button | a line in the accent 3 from the edge |

Flat buttons, as in tool bars, show nothing of this until the mouse is over
them. A drop-down is a button with a line near its end and behind it an arrow
that points to the left, towards the text. Under the mouse that line is yellow,
`#E7E774`.

Check boxes and radio buttons have the colors of buttons; on they are sunken
around a square or a dot in the accent. Text fields and lists are `#F5F5F5`. The
focus changes nothing about a text field.

The handles of scroll bars and sliders have the color of windows, and under the
mouse that of buttons. Three short grips lie in their middle. Pressing them
changes no more. With nothing to scroll the handle takes all the room between
the arrows. The two buttons of a spinner are small and do get darker while they
are held.

The chosen tab has the color of the page below it, `#DDDDD0`, and stands 3
pixels above the others, which are lighter, `#E6E6E0`. The label of a group is
bold. Up to seven knobs lie between two views, each a light and a dark corner.

## Menus {#menus}

Menus have the color of windows with a light and a dark edge, menu bars two
lines below them, `#DCDCC3` and `#F9F9F4`. The chosen item and an open title of
a menu bar are boxes in the accent without their corner pixels, with nearly
white text. The mark of an item is a tick in the color of its label.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, menus | `#EEEEE0` | `#3C3C38` |
| Text | `#000000` | `#E6E6E0` |
| Disabled text | `#747474` | `#9A9A92` |
| Lists, text fields; disabled | `#F5F5F5`; `#E9E9E9` | `#242422`; `#30302E` |
| Buttons; under the mouse; pressed; disabled | `#DDDDD0`; `#FFFFF0`; `#CCCCC0`; `#D6D6D6` | `#50504A`; `#62625C`; `#34342F`; `#454545` |
| Their line, light and dark edge | `#5B5B50`, `#FFFFFF`, `#CACAB7` | `#1F1F1E`, `#69695F`, `#474742` |
| Tabs that are not chosen | `#E6E6E0` | `#464640` |
| Lanes; their line | `#C3C3A0`; `#676751` | `#2D2D2B`; `#171716` |
| Line of fields; their dark edge | `#ADAD86`; `#DCDCC3` | `#272725`; `#353532` |
| Line of groups | `#9B9B83` | `#343432` |
| Arrow of a drop-down | `#2D2D2A` | `#E6E6E0` |
| What is chosen, progress, marks | `#5F7CA8`, the accent | the same |
| Text on it | `#F5F5F5` | the same |
| Window frame | see [below](#frame) | the same |

The light colors are measured. So are the dark ones, except those of text and
arrows: the theme has no dark variant, but its engine computes all edges and
states from a few colors. It was given dark ones, `#3C3C38` for windows,
`#50504A` for buttons and `#242422` for fields, which are chosen here.

The accent of the system takes the place of `#5F7CA8`: in the default button,
the marks of check boxes and radio buttons, progress bars, and what is chosen in
menus, lists and text. On light accents the text is black. The window frame
keeps its colors, as in the original, where it is an image.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use,
rounded to whole pixels; lines, scroll bars and window frames do not.

| Part | Size |
| --- | --- |
| Button | a line of the font, and 10 |
| Drop-down | a line of the font, and 12; the line 21 from its end, the arrow 5 × 9 |
| Text field | a line of the font, and 8 |
| Check box, radio button | 11 × 11, 12 × 12; the square 5 × 5, the dot 6 × 6 |
| Buttons of a spinner | arrows of 5 × 3 |
| Slider | a lane of 5; the handle 31 × 15 |
| Switch | 36 × 16 |
| Progress bar | 20 high, the bar 2 inside |
| Tab | a line of the font, and 11 with the line of the page |
| Item of a menu | a line of the font, and 6; its label 21 from the left |
| Titles of columns | 25 |
| Scroll bar | 15; arrows of 7 × 4 |
| Knobs between two views | up to seven, 3 × 3, one every 5 pixels |
| Title bar | 21 with the lines around the window and the content |
| Window frame | 5 at the sides and below |
| Buttons of a window | 13 × 13, one every 15 pixels |

The switch is chosen, all others are measured.

## Window frame {#frame}

A line, `#2D2D2D`, goes around the window and another around its content.
Between them the frame is three pixels wide: a light one, `#7AADC9`, a blue one,
`#257EB2`, and a dark one, `#0A567F`. The title bar is as blue, with a light row
above, `#76AAC7`, and a dark one below, `#0C5B85`.

With the focus the left side is sand, `#EFECE1`, `#FBF1CA` and `#E0D0A1`, and a
beach lies at the left end of the title bar: sand, `#FAF0C9`, below the title,
which gets damp and dark towards the water, a slanted line of foam, `#D8EDEC`,
shallow water, `#1CAEC4`, another wave that breaks in it, and the deep blue sea.
The shore is as far from the left as the title needs, so the title always stands
on sand. The edge below the window has a beach of its own, half as far to the
right.

Without the focus all is blue. The title is black on the sand, and white without
the focus.

The buttons are boxes with a nearly white rim and white signs with a dark
shadow: a line that minimizes, a square that maximizes and a cross that closes.
The box is lighter under the mouse, `#6EAED1`, and dark while pressed,
`#0A567F`. The focus does not change them. A window that cannot be resized has
no button that maximizes.

The frame and the upper 3 rows of the title bar resize the window, by the corner
within 20 pixels of it. The rest of the title bar moves it. Windows without a
title bar have the frame all around. There is no shadow around the window.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; labels and titles are plain, only those of groups are bold. How a
program or the user switches fonts is described for [the Adwaita
look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **The version:** only Debian 3.1 was measured, with GTK 2.6.4, the engine of
  LighthouseBlue 2.6.1, Metacity 2.8.8, GNOME's themes 2.8.2 and the font
  Bitstream Vera Sans. Other releases can look different.
- **The beach** is drawn anew, with gradients. In the original it is an image;
  its grains of sand, the uneven edge of its waves and the spray are missing.
- **The button at the left**, a starfish that opens the menu of the window, is
  missing. NewGUI has no such button. The title begins further to the left
  instead, and the shore with it.
- **A title that is too long** ends in an ellipsis.
- **Dark variant:** the theme has none. Its engine was measured with dark colors
  chosen here. The text of disabled labels and the arrow of a drop-down are
  lighter than the engine's, which one could hardly see.
- **The white copy below disabled text** is missing in dark windows, and on
  buttons and items that have an icon.
- **Drop-downs** follow GTK's option menus. Its newer combo boxes have an arrow
  that points down.
- **The chosen tab** has a plain label. In GTK it is bold; NewGUI has one font
  for all tabs.
- **The light line** at the upper edge of a page of tabs is missing.
- **Focus of check boxes and radio buttons** is a square of dots around the
  mark. GTK draws the dots around the label.
- **Focus of a list** is a line in the accent around it, because NewGUI does not
  draw one around the row. In GTK dots surround the row.
- **A chosen row** keeps the accent when its list has no focus. In GTK it gets
  gray, `#BBBBB0`.
- **Chosen text** has a pale tone of the accent behind it, because NewGUI keeps
  the color of the text.
- **Radio items of a menu** have the tick of the others, not a dot: NewGUI does
  not tell the look what an item is.
- **Sliders:** the part before the value is colored only if the program gives a
  color for it. GTK never colors it.
- **Progress bars** without a known end do not move: a look gets no course of
  time.
- **Bars in the cells of a list** have a pale tone of the accent, since NewGUI
  writes text over them.
- **Switches** have no model in GTK 2: a lane that has the accent where it is
  on, with the handle of a scroll bar.
- **Tool tips** have the color of windows. They were not measured.
- **Links** are blue, violet once visited, and lighter in dark colors. They were
  not measured.
- **Invalid text field** has a red line, `#B00020`, or `#FF8A8A` in dark colors.
  GTK has no color for it.

## Measuring again {#measuring}

`liboceandreamlook/tools/measure/` holds what the values were measured with: a
container with packages of Debian 3.1, `controls.py` and `frames.py`, which show
GTK's controls and windows and take the pictures, `mouse.py`, which moves the
mouse and drags the edges, and the scripts that start it all without a screen or
a network. The packages come from Debian's archive; `SHA256` has the checksum of
each. The themes and Metacity are under the GNU General Public License, GTK is
under the GNU Lesser General Public License. The repository contains nothing of
them.

```sh
cd liboceandreamlook/tools/measure
docker build -t ocean-dream-measure .  # downloads the packages
./run.sh ~/measure > ~/measure.txt     # needs Python with Pillow
```

The text shows what a drag at each part of the frame did, position and size
before and after, then the parts of the pictures the values were read from, a
character for each pixel, with the colors below, and the colors along the title
bar and the edge below. `names.txt` beside the pictures has the sizes GTK's
controls ask for. The pixels in the look's tests are from these pictures.
