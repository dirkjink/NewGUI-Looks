# The look Window Maker

`libwindowmakerlook` draws NewGUI's controls and window frames after Window
Maker, a window manager for the X Window System that follows the desktop of
NeXTSTEP, and after WINGs, the library its own settings program is made with:
buttons in a cool gray with a white edge and, below and at the right, a dark and
a black one, white for what is pressed, on or chosen, handles with a dimple,
tabs with slanted sides, menus from sand to white, and a dark red title bar with
a button at each end. Its colors are those Debian 3.1 gave Window Maker. Its ID
is `windowmaker`, its display name "Window Maker". It needs only the core
drawing profile (conformance level C1), so it runs on every backend of NewGUI.

**Typical operating system:** Linux and BSD with the window manager Window Maker
instead of a desktop, such as Debian 3.1, in which it was measured.

![NewGUI's gallery in the look Window Maker: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-windowmaker-light.png)

The values below were measured in Debian 3.1, from the pixels of Window Maker's
own frames and menus and of a small program with the controls of WINGs, in every
state; the frames also with a green and a pale title bar. The code is written
from these numbers. It contains no code, image or font of Window Maker or WINGs.
The look is not made by those who made them, and differs from the original [in
many places](#differences).

It is related to [the look NeXTSTEP](nextstep-look.md), but not the same: that
one is black and gray, with the scroll bars, menus and check boxes of NeXTSTEP.

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libwindowmakerlook_plugin`,
the file `ngui-look-windowmaker.so` and the look `windowmaker`.

## Shades {#shades}

The edges of title bars and menus are shades of the color below them: the same
amount is added to each channel, or taken from it, up to the limits of the
channel.

| Shade | Amount | In a menu, at its left | In the active title bar, at its right |
| --- | --- | --- | --- |
| Color | 0 | `#C6B9AE` | `#850B22` |
| Light line, above and at the left | +80 | `#FFFFFE` | `#D55B72` |
| Dark line, below and at the right | −40 | `#9E9186` | `#5D0000` |

Where a light and a dark line of the title bar meet, the pixel gets +40.

## Boxes {#boxes}

All lines are one pixel wide. Light is `#FFFFFF`, dark `#515551`; paper is the
color of windows.

| Box | Above and at the left, from outside | Below and at the right, from outside | Where |
| --- | --- | --- | --- |
| Raised | light | black, dark | buttons, handles, check boxes, drop-downs, the page of tabs |
| Pressed | black | light | pressed buttons, the groove of a slider |
| Sunk | dark, black | light, paper | buttons that are on, lists, progress bars, titles of columns |
| Field | dark, dark | light, paper | text fields |
| Rule | dark, light | light, dark | groups |
| Lane | black, paper | black, paper | scroll bars |

## Controls {#controls}

| State | A button |
| --- | --- |
| At rest, under the mouse | the raised box |
| Pressed | the pressed box in white; the label moves a pixel to the lower right |
| On | the sunk box in white |
| On and pressed | the pressed box in the color of windows |
| With the focus | every other pixel of a line 3 from the edge is black |
| Default button | a black line around it |
| Disabled | as at rest, with dark text |

Flat buttons, as in tool bars, show nothing of this until the mouse is over
them. The mouse alone changes no other control.

A check box is a raised box with an engraved check mark; a radio button is a
sunk circle with a white disk. Pressed, either looks as if it were on. A
drop-down has a small raised bar with a shadow at its right; a button with a
menu, the arrow beside a submenu and that of a tree have an outlined triangle.

Scroll bars have a black line around them. Their handle and their buttons are
raised; the handle has a dimple in the middle, as does the handle between two
views. A pressed button is white, with a dark arrow. With nothing to scroll
there are neither buttons nor a handle. The handle of a slider has a line across
its middle.

A progress bar is filled up to a black line, half in the color of windows and
half in the dark gray, and has marks at its lower edge like a ruler: a mark 6
high at every tenth, one 3 high between two.

Tabs lean outwards on both sides. The chosen one has the color of its page and
is open to it; the others are darker.

A menu gets from sand to white from its left to its right side. A chosen item is
all white; a marked one has the check mark of a check box. Chosen rows of a list
are white from side to side; lists have the color of windows. Titles of columns
are sunk dark boxes with bold white text.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, controls, lists | `#AEAAAE` | `#3A383A` |
| Light line | `#FFFFFF` | `#6E6C6E` |
| Dark line | `#515551` | `#1E1F1E` |
| Lanes of scroll bars and sliders, done part of a progress bar | `#808080` | `#2C2C2C`; the done part `#545254` |
| Text fields | `#FFFFFF` | `#242324` |
| Text, arrows | `#000000` | `#E8E8E8` |
| Disabled text | `#515551` | `#8E908E` |
| What is chosen, on or pressed, tool tips | `#FFFFFF`, with black text | `#6E6C6E`, with white text |
| Tabs that are not chosen, their light line | `#848484`, `#D9D9D9` | `#2C2B2C`, `#545254` |
| Titles of columns | `#515551` | `#545754` |
| Menus, at the left and at the right | `#C6B9AE`, `#FFFFFF` | `#4A4440`, `#6E6966` |
| Active title bar, lower right corner | `#850B22`, with a white title | the same |
| Title bar without the focus, lower right corner | `#C6B9AE`, with a black title | `#6B645C`, with a gray title |
| Bar below the window | `#A99D8E` | `#5A544C` |

The accent of the system takes the place of the red; the title on it is black or
white, whichever can be read. Progress bars and switches that are on take it
too.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use,
rounded to whole pixels; lines, scroll bars and window frames do not.

| Part | Size |
| --- | --- |
| Button, drop-down, text field | a line of the font, and 8 |
| Check box | 16; the mark 9 × 10 |
| Radio button | 15 |
| Room of either | 20, for the focus |
| Slider | 16 high; the handle 19 × 14 |
| Switch | 40 × 16 |
| Progress bar | 16 high |
| Tab | a line of the font, and 9; the sides lean by 8 |
| Item of a menu | a line of the font, and 4; the label 19 from the left |
| Titles of columns | 20 |
| Scroll bar | 20; its handle and buttons 16, the arrows 9 × 9 |
| Dimple | 7 × 7 |
| Title bar | 22, between two black lines |
| Buttons of a window | 22 × 22; the sign 10 × 10 |
| Bar below the window | 8; its ends 28 long |

## Window frame {#frame}

A black line goes around the window. The title bar has one below it, too. At its
left end is the button that minimizes, at its right one the button that closes,
each parted from the title by a black line; there is none that maximizes. The
two buttons and the part with the title each have a light line above and at the
left and a dark one on the other sides, but one gradient runs through all three:
it begins in the upper left corner of the bar with a darker color, 0.737 of the
one in the lower right corner it ends in. Every row is as far as the one above
it a little further to the right. The title is bold and stands at the left, 6
pixels from the button.

A pressed button is white, with a black line above and at the left and a black
sign, which moves a pixel to the lower right.

Below the content lies a bar of 8 rows: a dark one, a light one and 6 in
`#A99D8E`. Two notches part its ends. It resizes the window: the ends sideways
too, the middle only its height. Nothing else of the frame does. A window that
cannot be resized has no such bar. Windows without a title bar have the black
line and the bar alone. There is no shadow around the window.

Without the focus the title bar is sand, `#8C816D` to `#C6B9AE`, with a black
title and black signs; the bar below stays.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; titles of windows and of columns are bold, all other labels plain. How
a program or the user switches fonts is described for [the Adwaita
look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **The source:** only Debian 3.1 was measured, with Window Maker 0.91.0 and the
  font Bitstream Vera Sans, in the colors of Debian's settings. Window Maker's
  own settings and its many themes look different; the frame of the look
  NeXTSTEP shows the ones of a later release.
- **Dark variant:** WINGs has none. The dark colors here are chosen; the title
  bar keeps its red.
- **Accent:** Window Maker takes any color or picture for each part from its
  settings. Here the system's accent takes the place of the red, and colors
  progress bars and switches.
- **Patterns:** the lanes of scroll bars and sliders and the done part of a
  progress bar are every other pixel in one of two colors. Here they have the
  color between the two, which stays the same at any scale of the screen.
- **Focus:** WINGs shows it only by the cursor in a text field. Here buttons,
  check boxes, sliders and tabs have dots, and lists have them in their black
  line.
- **The dots of the focus in a drop-down** lie a pixel from its edge, nearer
  than in a button: NewGUI puts a bar into it that covers what is further
  inside.
- **Default button:** WINGs marks it with the sign of the return key. Here it
  has a black line around it.
- **Flat buttons** show nothing under the mouse in WINGs. Here they show their
  edges.
- **Check boxes that are neither on nor off, switches, spinners and menu bars**
  have no model. They are made of the same parts, but designed here.
- **Disabled drop-downs** have a gray label in WINGs, and so they have here; the
  text of the disabled items of a menu is a little lighter there, `#666666`.
- **Items of a menu** are boxes in WINGs, with a black line between two. Here
  the menu is one box, since NewGUI lets a look draw only the chosen item.
- **The mark of a menu's item:** that of the original was not measured. Here it
  is the one of a check box.
- **Titles of menus:** Window Maker's menu of programs has a title bar. NewGUI's
  menus have none.
- **Tool tips** are balloons with a rounded line in WINGs. Here they are white
  boxes with a black line.
- **Buttons of a scroll bar** lie side by side at one end in WINGs. Here one is
  at each end: NewGUI decides that.
- **Scroll bars** stand at the left of their list in WINGs, and at the right
  here.
- **Between two columns** WINGs leaves a gap of 4 pixels, and each column is a
  list of its own. Here the titles touch and the rows go through.
- **Tabs** overlap a little in WINGs; here they stand side by side. Those beside
  or below their page, which WINGs does not have, are boxes.
- **The handle of a slider:** where its lines meet the edge, WINGs leaves out a
  few pixels. Here the lines go through.
- **Sliders:** the part before the value is colored only if the program gives a
  color for it.
- **Marks of a progress bar** in the done part are up to a pixel beside those of
  the original.
- **Progress bars** without a known end do not move: a look gets no course of
  time.
- **Bars in the cells of a list** have a pale tone of the color of progress
  bars, since NewGUI writes text over them.
- **The other button of the mouse** opens Window Maker's menu on the title bar.
  NewGUI does not know such a menu.
- **Maximize:** Window Maker does it by its menu or two clicks. There is no
  button for it, here either; a program can still maximize its window.
- **Links** are blue, violet once visited, and lighter in dark colors. WINGs has
  none.
- **Invalid text field** has a red line, `#B00020`, or `#FF8A8A` in dark colors.
  WINGs has no color for it.

## Measuring again {#measuring}

`libwindowmakerlook/tools/measure/` holds what the values were measured with: a
container with packages of Debian 3.1, `controls.c`, a small program with the
controls of WINGs that also moves the mouse and takes the pictures, and the
scripts that start it without a screen or a network. The packages come from
Debian's archive; `SHA256` has the checksum of each. Window Maker is under the
GNU General Public License, WINGs under the GNU Lesser General Public License.
The repository contains nothing of them.

```sh
cd libwindowmakerlook/tools/measure
docker build -t windowmaker-measure .        # downloads the packages
./run.sh ~/measure > ~/measure.txt          # needs Python with Pillow
```

The text shows the parts of the pictures the values were read from, a character
for each pixel, with the colors below. Most patterns in the look's tests are
such parts.
