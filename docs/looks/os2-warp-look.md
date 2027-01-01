# The look OS/2 Warp

`libos2warplook` draws NewGUI's controls and window frames as OS/2 Warp 4 drew
its own: light gray surfaces with wide edges of white and gray, buttons with a
line around them, blue labels, tabs in colors of their own, and buttons that
stand on the window's frame beside its title. Its ID is `os2-warp`, its display
name "OS/2 Warp". It needs only the core drawing profile (conformance level C1),
so it runs on every backend of NewGUI.

**Typical operating system:** OS/2 Warp 4 of 1996; eComStation and ArcaOS come
from it.

![NewGUI's gallery in the look OS/2 Warp: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-os2-warp-light.png)

The values below were measured in OS/2 Warp 4 itself, English, in a virtual
machine: from the pixels of a small program that shows its controls, and from the
colors and sizes the system names. The code is written from these numbers. It
contains no code, image or font of OS/2, nor does this repository; who wants to
measure again needs an OS/2 of their own.

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libos2warplook_plugin`,
the file `ngui-look-os2-warp.so` and the look `os2-warp`.

## Surfaces {#surfaces}

An edge is one or two lines, of which each has one color above and at the left
and another one below and at the right.

| Edge | Outer line | Inner line | Used for |
| --- | --- | --- | --- |
| Raised | light, dark | light, dark | buttons, check boxes, thumbs, the buttons of scroll bars, spinners and drop-downs, signs of a tree |
| Pressed | dark, light | dark, light | the same while pressed, and buttons that are on |
| Field | dark, light | black, surface | text fields, lists, drop-downs |
| Window | dark, black | light, dark | windows and menus |
| Raised line | light, dark | | pages of tabs, buttons of a window |
| Sunken line | dark, light | | scroll bars, the active title bar, around check boxes |

Around the edge of a button are two more lines: a white one and a sunken one, or
two black ones for the default button and the one with the focus.

The shafts of sliders and progress bars are sunk deeper: three dark lines above
and at the left, a dark and a light one below and at the right.

OS/2 has a color of its own for each. The look takes them from the surface, so
that a dark window has edges too; for the gray of OS/2 the rules give the measured
colors:

| Shade | From the surface's color |
| --- | --- |
| Light | 130 % of its mean of the way to white, at least 25 % and at most all |
| Dark | a gray of 62.7 % of its mean |
| Scroll bars | a gray of 94.1 % of its mean |
| Disabled controls | the middle between each color and the surface |
| Disabled text and signs | half of the way to black, on a dark surface to white; 22 % in menus |

The mean is that of red, green and blue.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, controls, menus | `#CCCCCC` | `#3A3A3A` |
| Light and dark edge | `#FFFFFF`, `#808080` | by the rules above |
| Scroll bars | `#C0C0C0` | by the rules above |
| Text fields, lists, titles of columns | `#FFFFFF` | `#202020` |
| Text, signs, the focus | `#000000` | `#E6E6E6` |
| Labels and titles of groups | `#0000AA` | `#A8B8FF` |
| Active title bar, selected items of menus | `#2B00AA`, white text | `#4A34C8`, white text |
| Progress | `#0000AA` | `#4A34C8` |
| Selected rows | `#808080`, white text | `#6E6E6E`, white text |
| Inactive title bar, its text | `#808080`, `#CCCCCC` | `#565656`, `#CCCCCC` |
| Disabled items of menus | `#A0A0A0` | by the rules above |
| Tool tip | `#FFFFCC`, `#000000` | the same |

The tabs have one color after the other, `#55DBFF`, `#80DBAA`, `#8092FF`,
`#D5B6AA`, `#FFFFAA`, `#AA92AA`, `#FF9255`, `#FFDB55` and `#FFB6AA`, then the
first again. In the dark variant 35 % of them lie on the window's color.

The accent of the system takes the place of the blue of title bars, menus and
progress, with black text when it is bright. The dark colors are the look's own.

## Sizes {#sizes}

In pixels at 9 pt (12 pixels). Sizes of controls follow the font in use, rounded
to whole pixels; lines, scroll bars and window frames do not.

| Part | Size |
| --- | --- |
| Button | 26 high with the lines around it |
| Drop-down, text field | 22 high, more when the font's line needs it |
| Button of a drop-down | 15 wide and a line at its left, arrow of 6 × 3 |
| Check box, radio button | 13, in a square of 17 with the dots of the focus |
| Slider | shaft of 8, thumb 8 × 12, marks of 6 with a light line beside them |
| Progress bar | 8 high |
| Bar of a tab view | 24; the selected tab is a pixel higher than the others and reaches 4 into the page |
| Menu | items 18 high, label 17 from the edge, the color of a selected item 3 from it |
| Titles of columns | 17 high |
| Sign of a tree | 14 |
| Scroll bar | 14, with buttons at both ends and six lines on the thumb |
| Window frame | 4 at the sides, 5 above and below; 4 everywhere when it cannot be resized |
| Title bar | 18; its buttons stand in squares of 18 |
| Title bar of a floating window | 15; one button of 11 × 11 |

The mouse alone changes nothing but flat buttons. Nothing has a shadow.

## Window frame {#frame}

The title bar ends before the buttons, which stand on the frame: close, a square
cut from corner to corner, minimize, a small square, and maximize, a large one.
Close is always there and paler when the window cannot be closed; the others are
left out when they would do nothing. The active title bar is blue in a sunken
line, the others are gray without one. The frame resizes the window; its corners
reach 23 along the edges.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings, also in titles of windows; OS/2 was measured with its WarpSans of 9 pt.
How a program or the user switches this is described for
[the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **Title bars** have no sign at the left, which opens the window's menu in OS/2:
  NewGUI has no such button.
- **Dark variant:** OS/2 has none. The colors are the look's own.
- **What is disabled** is drawn with every other pixel in OS/2, as is the filling
  of a check box between on and off. The look draws the mean of the two colors.
- **Focus of a button** is marked by dots inside its edge, that of a check box
  around the box. In OS/2 the dots, gray on buttons, surround the label, whose
  place the look does not know when it draws them; those of a **tab** surround its
  title there and follow the tab's edge here. A **drop-down** has dots too;
  in OS/2 its text is selected.
- **Focus of a list** is not marked; in OS/2 dots surround the row the keys move.
- **Selected text** lies on a light gray. In OS/2 it is white on gray, but NewGUI
  keeps the text's color.
- **Labels of pressed buttons** stay where they are. In OS/2 they move a pixel to
  the lower right.
- **Tabs** lean 6 pixels on each side, not 8 to 10, so that NewGUI's titles have
  room, and end where the next one begins. In OS/2 they overlap, and the title of
  the selected one is bold.
- **Pages of tabs** have no part for a status line and for turning pages.
- **Spinner** has its buttons beside each other, with NewGUI's signs. In OS/2 they
  are two halves of one square, cut from corner to corner.
- **Labels of text fields, spinners and drop-downs** that belong to the control
  itself are black, while labels that stand alone are blue: NewGUI hands the first
  over like the titles of tabs, which are black in OS/2.
- **Scroll bars** at an end keep black arrows; OS/2 shows only the outline of the
  one that would do nothing.
- **Trees** have no lines between their rows: NewGUI has no part for them.
- **Color of a slider** shows in the shaft when the application asks for one. OS/2
  has none.
- **Edge of a split view** has a line at each side; OS/2 has no such part.
- **Switches** look like a field with a button in it, blue when on; OS/2 has none.
- **Invalid text field** has a red line around it, `#C00000`; OS/2 has no color
  for errors. **Links** are blue, and purple once visited, as in the browsers of
  the time. **Tool tips**, **flat buttons** and **pressed titles of columns** are
  the look's own too; these parts were not measured.
- **Radio items of a menu** have the mark of the others: NewGUI does not tell the
  look which of the two an item is.

## Measuring again {#measuring}

`libos2warplook/tools/measure/` holds what the values were measured with: a
container with QEMU and a compiler, both of a fixed day, a program for OS/2 that
shows its controls and windows, and the scripts that run it without a screen or a
network. OS/2 is not among them. One needs the disk of an installed one, once:

1. Create a disk and install OS/2 Warp 4 on it from a CD of one's own in
   `qemu-system-i386 -M pc -cpu pentium -m 64 -vga cirrus -global
   i8042.kbd-throttle=on`: "Easy Installation", without printers and network
   adapters. Without the last option OS/2 loses the keyboard. The disk has one
   partition, of the FAT kind.
2. For 256 colors at 640 × 480, install the driver "GENGRADD" of the CD:
   `DSPINSTL /PD:C:\OS2\INSTALL\GENGRADD.DSC /S:D:\OS2IMAGE /T:C: /U`.

The scripts only read that disk. In copies of it they put the program in the place
of the desktop, take pictures and print, as letters, the pixels in them:

```sh
cd libos2warplook/tools/measure
docker build -t os2-warp-measure .
./run.sh ~/os2-warp.qcow2 ~/measure > ~/measure.txt     # needs Python with Pillow
```

The pictures show 6 bits of a color, `#CF` for `#CC`; the look has the colors as
the system names them, which the text begins with.
