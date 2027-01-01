# The look Fluxbox

`libfluxboxlook` draws NewGUI's controls and window frames after Fluxbox, a
window manager for the X Window System that grew out of Blackbox, in its style
Meta: surfaces that get from light to darker gray, each in a black line, blue
for what is active, chosen or on, slate for what is pressed, and blue title bars
with signs drawn in thin lines. Its ID is `fluxbox`, its display name "Fluxbox".
It needs only the core drawing profile (conformance level C1), so it runs on
every backend of NewGUI.

**Typical operating system:** Linux and BSD with the window manager Fluxbox
instead of a desktop, such as Debian 3.1, in which it was measured.

![NewGUI's gallery in the look Fluxbox: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-fluxbox-light.png)

The values below were measured in Debian 3.1, from the pixels of Fluxbox's own
window frames, menus, bar and command window, in every state; also with green
title bars and with the font of the style. The code is written from these
numbers. It contains no code, style, image or font of Fluxbox. The look is not
made by those who made Fluxbox, and differs from it [in many
places](#differences).

A window manager has no controls: what is inside a window is up to each program.
Buttons, lists, sliders and the like are therefore **designed here**, from the
surfaces, lines, signs and colors of the parts that were measured.

How to see the look in NewGUI's gallery, and why icons of buttons can be missing
with a plugin, is the same as for [the Yaru look](yaru-look.md#gallery); the
target is `libfluxboxlook_plugin`, the file `ngui-look-fluxbox.so` and the look
`fluxbox`.

## Surfaces {#surfaces}

Every surface gets darker from its upper to its lower edge. The first row has
the upper color; each row after it is as far on the way to the lower color as it
is down the surface, so a high surface has the same two ends as a low one.

| Surface | Above | Below | Where |
| --- | --- | --- | --- |
| Gray | `#EFEFEF` | `#C6C3C6` | title bars without the focus, menus, the bar below a window; here also buttons, handles, titles of columns, tabs |
| Blue | `#849EC6` | `#526D8C` | the title bar of the active window; here also what is on, the chosen tab, progress bars |
| Slate | `#405060` | the same | pressed buttons |

A black line, one pixel wide, goes around each. A pressed button has a line in
0.74 of its color above and at the left, `#2F3B47`, and one in 1.49 of it on the
other sides, `#5F778F`; its sign is `#D6D7E7`.

## Controls {#controls}

| State | A button |
| --- | --- |
| At rest, under the mouse, disabled | the gray surface |
| On | the blue surface with a white label |
| Pressed | slate, with a light label |
| With the focus | a line inside the black one, in the blue of the lower edge; on a button that is on or pressed in the color of the label |
| Default button | a black line twice as wide |

Flat buttons, as in tool bars, show nothing of this until the mouse is over
them. The mouse alone changes no other control.

A check box is a white box with the blue square that marks an item in Fluxbox's
menus; a radio button is a circle with a disk of the same size. A drop-down is a
button with the arrow of Fluxbox's bar behind a line; while it is pressed, the
part with the arrow is slate.

The groove of a slider and the handle between two views look like the bar below
a window. Scroll bars are a gray lane in a black line, with a gray handle and
gray buttons; with nothing to scroll there are neither. Tabs are boxes in a row,
the chosen one blue.

A menu is one gray surface over its whole height. A chosen item is `#849EC6`
from side to side with white text, as is the chosen row of a list.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows | `#DAD9DA` | `#46474B` |
| Gray surface, above and below | `#EFEFEF`, `#C6C3C6` | `#54565A`, `#38393D` |
| Lines | `#000000` | `#000000` |
| Lists, text fields | `#FFFFFF` | `#242529` |
| Lanes of scroll bars, switches that are off | `#B8B6B8` | `#2C2D31` |
| Text, signs | `#000000` | `#E6E7EC` |
| Disabled text, title without the focus | `#949694` | `#8C8E92` |
| Line around groups | `#949694` | `#6A6C70` |
| Active title bar, above and below | `#849EC6`, `#526D8C`, with a white title | the same |

The accent of the system takes the place of the blue: it is the upper color, and
0.67 of it the lower one. Text on it is black or white, whichever can be read.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use,
rounded to whole pixels; lines, scroll bars and window frames do not.

| Part | Size | From |
| --- | --- | --- |
| Button, drop-down, text field | a line of the font, and 8 | chosen |
| Check box, radio button | 14; the mark 8 × 8 | the mark measured |
| Slider | the groove 6 high, the handle 11 × 18 | the groove measured |
| Switch | 36 × 16 | chosen |
| Progress bar | 14 high | chosen |
| Tab | a line of the font, and 6, above the line of the page | chosen |
| Item of a menu | a line of the font; the label 18 from the left | measured |
| Titles of columns | 18 | chosen |
| Scroll bar | 16; its arrows 6 × 5 | the arrows measured |
| Title bar | 18, between two black lines | measured |
| Buttons of a window | 16 × 16; the sign 12 × 12 | measured |
| Bar below the window | 4, between two black lines; its ends 20 long | measured |

## Window frame {#frame}

A black line goes around the window, and one parts the title bar from the
content. At the right are the buttons that minimize, maximize and close, a pixel
from each other and from the edges. Each has a gradient of its own, but no line.
The signs are drawn in lines of one pixel in `#D6D7E7`. The title is plain and
stands in the middle of the room beside the buttons.

A pressed button is slate, as described [above](#surfaces); its sign stays where
it is.

Below the content lies a gray bar of 4 rows between two black lines, whose ends
are parted by black lines. It resizes the window: the ends sideways too, the
middle only its height. Nothing else of the frame does. A window that cannot be
resized has neither such a bar nor the button that maximizes. Windows without a
title bar have the black line and the bar alone. There is no shadow around the
window.

Without the focus the title bar is gray, with its title and its signs in
`#949694`; the bar below stays.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; all labels are plain, as Fluxbox writes with one font only. How a
program or the user switches fonts is described for [the Adwaita
look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **Controls** have no model, as said above: only the frames, menus, the bar and
  the command window are Fluxbox's.
- **The style:** only Meta was measured, with Fluxbox 0.9.11 of Debian 3.1.
  Fluxbox comes with many styles, which look different.
- **The font:** the style names glisp, a small bitmap font. The sizes here are
  those with Bitstream Vera Sans at 12 pixels, as for the other looks; with
  glisp the title bar is 20 high instead of 18.
- **Dark variant:** the style has none. The dark colors here are chosen; the
  title bar keeps its blue.
- **Accent:** a style sets both ends of the blue. Here the system's accent is
  the upper one, and the lower one is calculated.
- **The button at the left** of the title bar shows a window on all workspaces.
  NewGUI does not know such a button, so there is none; the title is therefore
  in the middle of a wider room.
- **The other button of the mouse** opens the window's menu on the title bar.
  NewGUI does not know such a menu.
- **The bar at the edge of the screen** belongs to the desktop, not to a
  program. Only its arrows are used here.
- **Titles of menus:** Fluxbox's menus have one, in blue. NewGUI's menus have
  none.
- **The mark of a menu's item** is at the right in Fluxbox, where NewGUI has the
  short cuts. Here it is at the left.
- **The mark of a chosen item** cannot be seen in Fluxbox, since both have the
  same blue. Here it turns white.
- **The line between items** is black in Fluxbox and stands in a row as high as
  an item. Here it is NewGUI's own.
- **Menu bars** are designed here: the gray surface with a black line below.
- **Pressed drop-downs:** only the part with the arrow turns slate, since NewGUI
  writes the label in the color of the menu's items.
- **Sliders:** the part before the value is colored only if the program gives a
  color for it.
- **Progress bars** without a known end do not move: a look gets no course of
  time.
- **Bars in the cells of a list** have a pale tone of the color of progress
  bars, since NewGUI writes text over them.
- **Links** are blue, violet once visited, and lighter in dark colors. Fluxbox
  has none.
- **Invalid text field** has a red line, `#B00020`, or `#FF8A8A` in dark colors.
  Fluxbox has no color for it.

## Measuring again {#measuring}

`libfluxboxlook/tools/measure/` holds what the values were measured with: a
container with packages of Debian 3.1, `controls.py`, which opens two windows,
moves the mouse and takes the pictures, and the scripts that start it without a
screen or a network. The packages come from Debian's archive; `SHA256` has the
checksum of each. Fluxbox is under the MIT license. The repository contains
nothing of it.

```sh
cd libfluxboxlook/tools/measure
docker build -t fluxbox-measure .            # downloads the packages
./run.sh ~/measure > ~/measure.txt          # needs Python with Pillow
```

The text shows the parts of the pictures the values were read from, a character
for each pixel, with the colors below. The patterns of signs, arrows and window
buttons in the look's tests are such parts.
