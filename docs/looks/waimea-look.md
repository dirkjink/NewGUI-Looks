# The look Waimea

`libwaimealook` draws NewGUI's controls and window frames after Waimea, a window
manager for the X Window System, in its default style: a title bar whose blue
gets silver towards the lower left, a green edge below the window with golden
grips at its ends, and translucent menus. Its ID is `waimea`, its display name
"Waimea". It needs only the core drawing profile (conformance level C1), so it
runs on every backend of NewGUI.

**Typical operating system:** Linux and BSD with the window manager Waimea
instead of a desktop, such as Debian 3.1, in which it was measured.

![NewGUI's gallery in the look Waimea: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-waimea-light.png)

The values below were measured in Debian 3.1, with Waimea 0.4.0 as it starts
there, from the pixels of its window frames and menus: at rest, under the mouse
and pressed, with and without the focus, and on three backgrounds, which tell
how much of them shows through. The code is written from these numbers. It
contains no code, style, image or font of Waimea. The look is not made by those
who made Waimea, and differs from it [in many places](#differences).

Waimea draws window frames and menus. All controls are **designed here**, from
the surfaces, lines and signs of those two.

How to see the look in NewGUI's gallery, and why icons of buttons can be missing
with a plugin, is the same as for [the Yaru look](yaru-look.md#gallery); the
target is `libwaimealook_plugin`, the file `ngui-look-waimea.so` and the look
`waimea`.

## Surfaces {#surfaces}

Each surface gets from one color at its upper right corner to another at its
lower left one. The other two corners have the color between them:

| Surface | Upper right | Lower left | Where |
| --- | --- | --- | --- |
| Title bar | `#5060A0` | `#DFDFDF` | the active window |
| Title of a menu | `#8090C0` | `#405070` | here what is on, and the chosen tab |
| Edge below a window | `#90B098` | `#506058` | also splitters, progress bars, a switch that is on |
| Grips | `#FFF0A0` | `#C0A040` | the ends of that edge; also the handles of scroll bars, sliders and switches |
| Buttons | `#FFFFFF` | `#BFBFBF` | buttons, menu bars, titles of columns, tabs; chosen here |
| Gray | `#A0A0A0` | `#7F7F7F` | grooves, what is on but disabled; chosen here |

What is chosen in menus and lists gets lighter from the left to the right only,
from `#1A213F` to `#4D5573`.

A black line, one pixel wide, goes around each control, as it goes around the
window and between its parts. All corners are square. Whatever can be dragged is
golden.

## Controls {#controls}

| State | A button |
| --- | --- |
| At rest, under the mouse | light gray, with a black label |
| Disabled | the same, with a gray label |
| Pressed | its two colors change places; the label stays where it is |
| On | the blue of a menu's title, with a white label |
| On, disabled | gray, with a light gray label |
| With the focus | a line inside the other one, blue on gray and white on blue |
| Default button | a line twice as wide |

Flat buttons, as in tool bars, show nothing of this until the mouse is over
them.

Check boxes and radio buttons are white fields; on they are blue with a white
cross or dot. The cross is that of the button that closes a window. Text fields
and lists are white boxes. With the focus a blue line lies inside a text field;
that of a list is blue itself. With nothing to scroll only the light gray lane
of a scroll bar is left. Progress bars and splitters look like the edge below a
window.

## Menus {#menus}

In the original 60.4 percent of a menu are white; the rest is the desktop behind
it. Where the platform can blur what lies behind a menu, this look gives it the
same white, and the menu is translucent. Elsewhere it has the color it would
have over the blue of the original's desktop, `#4154A0`. In dark colors 80
percent are `#202020`, so that light text can be read over a white window too.

The chosen item is dark with white text. The mark of an item is a cross in the
color of its label; the sign of a submenu is the original's.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows | `#DFDFDF` | `#2B2B2B` |
| Menus that are not translucent | `#B4BBD9` | `#272A3A` |
| Title bar | `#5060A0` to `#DFDFDF` | `#5060A0` to `#3C3C3C` |
| Title bar without the focus | `#4A5BA0` to `#666E8C` | `#4A5BA0` to `#373E5C` |
| Buttons | `#FFFFFF` to `#BFBFBF` | `#5C5C5C` to `#383838` |
| Gray surfaces | `#A0A0A0` to `#7F7F7F` | `#4A4A4A` to `#303030` |
| Lines | `#000000` | `#000000` |
| Text, signs | `#000000` | `#F0F0F0` |
| Title, with its shadow | `#FFFFFF`, `#000000` | `#FFFFFF`, `#000000` |
| Title without the focus | `#222222` | `#B8B8B8` |
| Disabled text | `#666666` | `#9A9A9A` |
| Lists, text fields | `#FFFFFF` | `#1A1A1A` |
| Lanes of scroll bars, progress bars that are not done | `#C8C8C8` | `#1E1E1E` |
| Around groups | `#9F9F9F` | `#5A5A5A` |
| Line of the focus | `#5060A0` | `#8090C0` |

The other blues, the green and the gold are the same in both. The title bars,
the menus and the green and golden surfaces are measured in the light colors,
all others are chosen.

The accent of the system takes the place of `#5060A0`. The other blues are as
far from it as measured. Progress bars and switches have the accent instead of
the green; the edge of windows and splitters stay green. A title on a light
accent is black with a white shadow.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use,
rounded to whole pixels; lines, scroll bars and window frames do not.

| Part | Size | From |
| --- | --- | --- |
| Title bar | 17, between two lines | measured |
| Edge below a window | 3, between two lines; each grip 25 wide | measured |
| At the sides of a window | the line alone | measured |
| Signs of the buttons of a window | 9 × 9, that at the left 9 × 3 | measured |
| Buttons of a window | 15 × 15 | chosen |
| Title | ends 6 before the buttons at the right | measured |
| Sign of a submenu | 5 × 9 | measured |
| Button, drop-down, text field | a line of the font, and 8 | chosen |
| Check box, radio button | 13; the cross 7 × 7, the dot 5 × 5 | chosen |
| Slider | the groove 5 high, the handle 9 × 17 | chosen |
| Switch | 32 × 15 | chosen |
| Progress bar | 13 high | chosen |
| Tab | a line of the font, and 6, above the line of the page | chosen |
| Titles of columns | 18 | chosen |
| Scroll bar | 15 | chosen |
| Item of a menu | a line of the font, and 6; its label 18 from the left | chosen |

## Window frame {#frame}

At the left end of the title bar is a small flat box, which minimizes; at the
right end a box, which maximizes, and a cross, which closes. They are nothing
but signs on the bar. That of a pressed button turns green, `#506058`; the mouse
alone changes nothing.

The title stands at the right, before the buttons, with a shadow one pixel to
the right and down. Without the focus the whole frame is darker and the title
has no shadow.

The two golden grips resize the window, the left one to the left and down, the
right one to the right and down. The title bar and the line above it move it.
The green edge between the grips and the lines at the sides do nothing. A window
that cannot be resized looks the same, but has no button that maximizes. Windows
without a title bar have a line on three sides and the edge below. There is no
shadow around the window.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; labels and titles are plain. How a program or the user switches fonts
is described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **Controls**, as said above: none of them has a model.
- **The style:** only the default style of version 0.4.0 was measured, as Debian
  3.1 has it. Others look different.
- **Windows without the focus** are translucent in the original: 40 percent of
  the title bar and about half of the edge are the desktop. NewGUI cannot show
  it in a window frame. The colors are therefore those over the original's blue
  desktop. Their dark title is as hard to read as there.
- **Translucent menus:** the original shows only the desktop behind a menu, not
  the windows, and not blurred. Here the platform draws what lies behind,
  windows too, and blurs it. Without that the menu has a fixed color.
- **The chosen item of a menu** is lightest at the left in the original,
  `#CCCCCC`, black at the right, and translucent too. NewGUI writes labels at
  the left, where white text could not be read. So the light end is at the
  right, darker, and nothing shows through.
- **Labels of menus** stand at the left, those of the original at the right. Its
  marks are `[x]` and `[ ]` at the right end; here a cross stands before the
  label.
- **Titles of menus:** the original has a blue bar with a title above the items.
  NewGUI's menus have none.
- **The button at the left** rolls the window up in the original. NewGUI does
  not know this; here it minimizes, for which the original has no button.
- **A window that cannot be resized** has no button that maximizes here. In the
  original all buttons stay.
- **The font:** Waimea writes titles and menus in a font of the X server, about
  6 pixels a letter. Here it is the font of the program. A title that is too
  long runs under the buttons at the right in the original; here it ends in an
  ellipsis before them.
- **Sizes of menu items:** 15 high in the original, here they follow the font.
- **Focus of controls:** the original has none. The line of the focus is chosen.
- **Dark variant:** the original has none. The dark colors here are chosen; the
  blues, the green and the gold stay.
- **Accent:** the style has fixed colors. Here the blue follows the system's
  accent.
- **Pressed drop-downs:** only the surface of the part with the arrow changes,
  since NewGUI draws the label apart from it.
- **Sliders:** the part before the value is colored only if the program gives a
  color for it.
- **Progress bars** without a known end do not move: a look gets no course of
  time.
- **Bars in the cells of a list** have a pale tone of the color of progress
  bars, since NewGUI writes text over them.
- **Links** are blue, violet once visited, and lighter in dark colors. The
  original has none.
- **Invalid text field** has a red line, `#B00020`, or `#FF8A8A` in dark colors.
  The original has no color for it.

## Measuring again {#measuring}

`libwaimealook/tools/measure/` holds what the values were measured with: a
container with packages of Debian 3.1, `controls.py`, which opens windows and
menus, moves the mouse, drags the edges and takes the pictures, `keys.py`,
without which Waimea leaves out the actions of the mouse, and the scripts that
start it all without a screen or a network. The packages come from Debian's
archive; `SHA256` has the checksum of each. Waimea is under the GNU General
Public License. The repository contains nothing of it.

```sh
cd libwaimealook/tools/measure
docker build -t waimea-measure .             # downloads the packages
./run.sh ~/measure > ~/measure.txt          # needs Python with Pillow
```

The text shows what a drag at each part of the frame did, position and size
before and after, and the parts of the pictures the values were read from, a
character for each pixel, with the colors below. What differs between the black
and the white background is translucent. The pixels of window frames in the
look's tests are from these pictures.
