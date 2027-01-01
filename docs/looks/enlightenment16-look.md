# The look Enlightenment 0.16

`libenlightenment16look` draws NewGUI's controls and window frames after
Enlightenment 0.16, a window manager for the X Window System, in its theme
Winter: light surfaces in fine dark lines with cut corners, which turn blue
under the mouse and are lit from below when pressed, and blue title bars with
round corners and three round buttons. Its ID is `enlightenment16`, its display
name "Enlightenment 0.16". It needs only the core drawing profile (conformance
level C1), so it runs on every backend of NewGUI.

It is not the look `enlightenment`, which follows the desktop that later
versions of Enlightenment became: [The look
Enlightenment](enlightenment-look.md).

**Typical operating system:** Linux and BSD with the window manager
Enlightenment 0.16 instead of a desktop, such as Debian 3.1, in which it was
measured.

![NewGUI's gallery in the look Enlightenment 0.16: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-enlightenment16-light.png)

The values below were measured in Debian 3.1, from the pixels of Enlightenment's
own window frames, menus, settings dialogs and the box it puts icons in, at
rest, under the mouse and pressed. The code is written from these numbers. It
contains no code, theme, image or font of Enlightenment. The look is not made by
those who made Enlightenment, and differs from it [in many
places](#differences).

The dialogs have buttons, check boxes, radio buttons and sliders. Text fields,
drop-downs, lists, tabs and the like have no model there; they are **designed
here**, from the surfaces, lines and colors of the parts that were measured.

How to see the look in NewGUI's gallery, and why icons of buttons can be missing
with a plugin, is the same as for [the Yaru look](yaru-look.md#gallery); the
target is `libenlightenment16look_plugin`, the file
`ngui-look-enlightenment16.so` and the look `enlightenment16`.

## Surfaces {#surfaces}

A surface gets darker from its first to its last row, at the handle of a level
slider from its left to its right column.

| Surface | From | To | Where |
| --- | --- | --- | --- |
| Gray | `#F4F4F4` | `#D7D6D6` | buttons, check boxes, radio buttons, handles of sliders |
| Blue | `#DBE5F4` | `#C1C9D6` | the same under the mouse, but not the handles |
| Pressed | `#C1C9D6` | `#DBE5F4` | the same pressed, and the handles too |
| Groove of a slider | `#D7D6D6` | `#F4F4F4` | also progress bars and switches here |
| Title bar | `#D4DEEC` | `#B3BBC7` | the active window; here also the chosen tab |
| Title bar without the focus | `#ECEDEC` | `#C7C7C7` | the other windows |
| Lane of a scroll bar | `#D3DBE8` | `#B3BBC9` | here a shade of the accent |
| Chosen item of a menu | `#F5F5F5` | `#C1C1C1` | between two black lines |

A line, one pixel wide in `#525252`, goes around each. It leaves out the
corners, in steps. The numbers are the pixels missing in each row, from the
outermost one on:

| Corner | Missing |
| --- | --- |
| Button, check box | 1 |
| Handle and ends of the groove of a slider | 2, 1 |
| Radio button, button of a window | 3, 2, 1 |
| Window, menu | 5, 3, 2, 1, 1 |

## Controls {#controls}

| State | A button |
| --- | --- |
| At rest, disabled | the gray surface |
| Under the mouse | the blue surface |
| Pressed, on | the blue surface the other way round; the label stays where it is |
| With the focus | a line inside the other one, in 0.6 of the accent, in dark colors in 1.5 of it |
| Default button | a line twice as wide |

Flat buttons, as in tool bars, show nothing of this until the mouse is over
them.

A check box that is on has a cross of 4 × 4 pixels in `#6C6C6C`, a radio button
a disk of that size in the color of text. Handles of sliders do not change under
the mouse, only when they are held.

A drop-down is a button with an arrow behind a line; under the mouse and
pressed, only the part with the arrow is blue. Scroll bars are a blue lane with
a handle in the color of windows and gray buttons; with nothing to scroll there
are neither, and the lane is empty. Tabs stand in a row whose outer corners are
those of a window, the chosen one blue like a title bar.

A menu has the color of windows in a line with the round corners of a window.
The chosen item is a gray surface between two black lines, from side to side,
and its text stays as it is. The sign of a submenu is three bars that get
shorter. The chosen row of a list has the blue that a window's button has under
the mouse, `#BFC8D5`.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, menus | `#F4F3F2` | `#3E4043` |
| Gray surface, from and to | `#F4F4F4`, `#D7D6D6` | `#5A5C60`, `#43454A` |
| Lines | `#525252` | `#17181A` |
| Lists, text fields | `#FFFFFF` | `#2B2C2F` |
| Text, disk of a radio button | `#464646` | `#E2E3E5` |
| Cross of a check box | `#6C6C6C` | `#D0D1D4` |
| Disabled text | `#9C9B9A` | `#8E9095` |
| Title without the focus | `#808080` | `#8E9095` |
| Around groups, above and at the left | `#B9B8B7` | `#222326` |
| Around groups, below and at the right | `#D6D5D3` | `#5A5C60` |
| Middle of the bar below a window | `#EFEFEF` | `#4A4C50` |
| The blue all others are made from | `#B3BBC7` | `#5E6B80` |

The blues of the original are shades of one: 1.187 of it is the upper end of a
title bar, 1.224 and 1.076 are the ends of a surface under the mouse, 1.069 is
the button of a window. The accent of the system takes its place. Text on it is
dark, or white where that could not be read.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use,
rounded to whole pixels; lines, scroll bars and window frames do not.

| Part | Size | From |
| --- | --- | --- |
| Button, drop-down, text field | a line of the font, and 8 | chosen; 22 with the original's smaller font |
| Check box, radio button | 10; the mark 4 × 4 | measured |
| Slider | the groove 6 high, the handle 9 × 12 | measured |
| Switch | 36 × 16 | chosen |
| Progress bar | 12 high | chosen |
| Tab | a line of the font, and 6, above the line of the page | chosen |
| Item of a menu | a line of the font, and 2; the label 18 from the left | chosen |
| Titles of columns | 18 | chosen |
| Scroll bar | 15; its arrows 8 × 8 | chosen; 6, with a handle 8 high and no arrows, in the original |
| Title bar | 19, between two lines | measured |
| Buttons of a window | circles of 10, 3 from each other | measured |
| Bar below the window | 5, between two lines; its ends 21 long | measured |

## Window frame {#frame}

A line goes around the window, with round corners, and one parts the title bar
from the content. The title is bold and stands at the left, with a faint shadow
a pixel to its lower right. At the right are three round buttons: the minus
minimizes, the plus maximizes, the dot closes. Their inside is `#F4F3F2` with a
sign in `#B3B3B4`. Under the mouse the inside is `#BFC8D5`; pressed, the sign is
`#6C6C6C` as well.

Below the content lies a bar of 5 rows between two lines. Its ends have the
colors of the title bar and are parted by lines from the middle, which is
`#EFEFEF`. It resizes the window: the ends sideways too, the middle only its
height. Nothing else of the frame does. A window that cannot be resized has the
bar as well, but not the button that maximizes. Windows without a title bar have
the line and the bar alone. There is no shadow around the window.

Without the focus the title bar and the ends of the bar below are gray, with the
title in `#808080`; the buttons stay.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; labels are plain, titles of windows bold. How a program or the user
switches fonts is described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **The theme:** only Winter was measured, the one Enlightenment 0.16.7 starts
  with in Debian 3.1. Other themes look different, down to the shape of the
  windows.
- **The font:** the theme writes with Bitstream Vera Sans at 6 to 10 points. The
  sizes here are those with a font of 12 pixels, as for the other looks. Labels
  have no shadow; in Enlightenment all have one. Only the title of a window has
  it here.
- **Controls without a model**, as said above: text fields, spinners,
  drop-downs, switches, progress bars, lists, tabs, groups with a label and menu
  bars.
- **Focus and disabled controls:** the dialogs show neither. The line of the
  focus and the gray are chosen.
- **Dark variant:** the theme has none. The dark colors here are chosen.
- **Accent:** the theme has fixed images. Here all blues are calculated from the
  system's accent.
- **Tool tips** are speech bubbles in Enlightenment, with small ones that lead
  to them. NewGUI's tool tips are plain boxes; they have the colors of the
  window.
- **Titles of menus** and the narrow bar below their items, both blue: NewGUI's
  menus have neither.
- **The mark of a menu's item** is the cross of a check box. The menus that were
  measured have no marks.
- **An open submenu:** the lines around its item are gray in Enlightenment. Here
  they stay black.
- **Scroll bars** are half as thick in Enlightenment and have no buttons, and
  the only one that was measured belongs to the box for icons. Here they are
  wide enough to be taken in a document.
- **Pressed drop-downs:** only the part with the arrow turns blue, since NewGUI
  writes the label in the color of the menu's items.
- **The button that maximizes** is missing in a window that cannot be resized.
  In Enlightenment it stays, as does here the bar below.
- **The other buttons of the mouse** open the window's menu on the title bar.
  NewGUI does not know such a menu.
- **The bar to change desktops, the pager and the box for icons** belong to the
  desktop, not to a program.
- **Sliders:** the part before the value is colored only if the program gives a
  color for it.
- **Progress bars** without a known end do not move: a look gets no course of
  time.
- **Bars in the cells of a list** have a pale tone of the color of progress
  bars, since NewGUI writes text over them.
- **Links** are blue, violet once visited, and lighter in dark colors.
  Enlightenment has none.
- **Invalid text field** has a red line, `#B00020`, or `#FF8A8A` in dark colors.
  Enlightenment has no color for it.

## Measuring again {#measuring}

`libenlightenment16look/tools/measure/` holds what the values were measured
with: a container with packages of Debian 3.1, `controls.py`, which opens
windows and Enlightenment's dialogs, moves the mouse and takes the pictures, and
the scripts that start it without a screen or a network. The packages come from
Debian's archive; `SHA256` has the checksum of each. Enlightenment is under a
license like that of the X Window System. The repository contains nothing of it.

```sh
cd libenlightenment16look/tools/measure
docker build -t e16-measure .                # downloads the packages
./run.sh ~/measure > ~/measure.txt          # needs Python with Pillow
```

The text shows the parts of the pictures the values were read from, a character
for each pixel, with the colors below. The patterns of marks, handles, corners
and window buttons in the look's tests are such parts.
