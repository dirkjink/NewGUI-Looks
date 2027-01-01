# The look IceWM

`libicewmlook` draws NewGUI's controls and window frames after IceWM, a small window manager for
the X Window System that draws its own menus, dialogs, lists and task bar: buttons in a warm gray
with a white edge and, below and at the right, a dark and a black one; scroll bars, chosen rows
and the frame of the active window in tan; and a title bar from white to sand with boxed signs. It
follows the theme icedesert, which IceWM took in Debian 3.1 when no other was chosen. Its ID is
`icewm`, its display name "IceWM". It needs only the core drawing profile (conformance level C1),
so it runs on every backend of NewGUI.

**Typical operating system:** Linux and BSD with the window manager IceWM instead of a desktop,
such as Debian 3.1, in which it was measured.

![NewGUI's gallery in the look IceWM: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-icewm-light.png)

The values below were measured in Debian 3.1, from the pixels of IceWM's own frames, menus,
dialogs, lists and task bar in every state: in the theme's own colors, with a green in place of
the tan, and in dark colors. The code is written from these numbers. It contains no code, image or
font of IceWM or its themes. The look is not made by those who made them, and differs from the
original [in many places](#differences).

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libicewmlook_plugin`,
the file `ngui-look-icewm.so` and the look `icewm`.

## Shades {#shades}

Every box has two shades of its own color: each of its channels multiplied by a factor. The look
calculates them in the same way, so that they fit any color.

| Shade | Factor | Of a control | In the accent | Of the frame without the focus |
| --- | --- | --- | --- | --- |
| Color | 1 | `#DCD9D9` | `#C1B9AF` | `#C2C2C2` |
| Light line | 4/3 | `#FFFFFF` | `#FFF7EA` | `#FFFFFF` |
| Dark line | 2/3 | `#939191` | `#817B75` | `#818181` |

## Boxes {#boxes}

All lines are one pixel wide.

| Box | Above and at the left | Below and at the right | Where |
| --- | --- | --- | --- |
| Button | light | black, and dark inside it | buttons, handles, menus, window frames, titles of columns, tabs |
| Pressed | black, and dark inside it | light | what is pressed or on |
| Sunk | dark | light | scroll bars, chosen items of a menu, text fields, lists, check boxes, sliders, progress bars |
| Rule | dark, and light beside it | – | groups, separators, the arrow of a drop-down |

In a sunk box the two corners in which the colors meet have neither of them. The buttons of a
scroll bar lack the dark line when they are pressed.

## Controls {#controls}

| State | A button |
| --- | --- |
| At rest, under the mouse | the box of a button |
| Pressed | the pressed box; the label and the dots of the focus move a pixel to the lower right |
| On | the pressed box in the accent |
| With the focus | every other pixel of a line 2 from the edge is black, but not the one in the upper left corner |
| Default button | a black line around it |
| Disabled | as at rest, without the accent; gray text with a light copy a pixel to the lower right |

Flat buttons, as in tool bars, show nothing of this until the mouse is over them. A drop-down is a
button with the arrow of a scroll bar behind a rule.

Scroll bars are sunk boxes in the color of windows. Their buttons and their handle are in the
accent; across the middle of the handle lie six dark lines, each with a light one beside it.
Neither the mouse nor a press changes the handle. An arrow is gray when there is nothing to
scroll. Sliders, switches and the handle between two views have the same lines.

A menu has the edges of a button. A chosen item is a sunk box in the accent, whose edges are
shades of the menu; a marked one has a diamond, and one with a submenu a solid arrow. Chosen rows
of a list are flat in the accent from side to side; lists have the color of windows.

IceWM has no check boxes, tabs, sliders, progress bars and switches. Here they are made of the
same parts: a check box is a sunk white box with a cross, a radio button the diamond of the menus,
larger and sunk, with a smaller one in it. A slider is a scroll bar without buttons. The chosen
tab is two pixels higher and open to its page.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, controls, menus, lists, tool tips | `#DCD9D9` | `#3C3A3A` |
| Text fields, check boxes | `#FFFFFF` | `#262424` |
| Text, arrows | `#000000` | `#E6E6E6` |
| Disabled text | `#808080` | `#8C8C8C` |
| What is chosen or on, scroll bars, progress, active frame | `#C1B9AF`, with black text | `#6B6257`, with white text |
| Lower edge of the active title bar | `#DDC5A7`, with a black title | `#7D6A50`, with a white title |
| Frame and title bar without the focus | `#C2C2C2`, with a black title | `#3C3A3A`, with a gray title |

The accent of the system takes the place of the tan and of the sand; the text on it is black or
white, whichever can be read.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use, rounded to whole
pixels; lines, scroll bars and window frames do not.

| Part | Size |
| --- | --- |
| Button, drop-down | a line of the font, and 8 |
| Text field | a line of the font, and 8 |
| Check box, radio button | 13, with 2 on every side for the focus |
| Slider | 16 high; the handle 30 × 14 |
| Switch | 40 × 16 |
| Progress bar | 16 high |
| Tab | a line of the font, and 11 |
| Item of a menu | a line of the font, and 4; the diamond 10 × 9, the arrow 5 × 9 |
| Titles of columns | 25 |
| Scroll bar | 16; the arrows 7 × 4; the lines of the handle 7 long |
| Title bar | 20 |
| Window frame | 4; that of dialogs 2 |
| Buttons of a window | 20 × 20, side by side; the box 18 × 18, the sign up to 12 × 12 |

## Window frame {#frame}

The frame is a button in the accent, 4 pixels wide. In it lies the title bar. Its first two rows
are white, and from there it gets darker evenly down to the sand in its last row. The title stands
at the left, 4 pixels from the frame.

At the right end are the buttons that minimize, maximize and close, up to the frame. Each is a box
without corners, with a line 2 pixels wide that gets lighter where the title bar gets darker, and
a black sign. Under the mouse all of it is half as far from white, and the sign is gray. Pressed,
the box is flat inside, `#F0E6DA`. What would do nothing is left out, and the others move up.

Without the focus the frame and the title bar are gray. In dark colors the title bar begins with a
lighter shade of its color instead of white, and the signs do not get paler under the mouse.
Floating windows, and those without a title bar, have the narrower frame of dialogs. The frame
resizes the window, by the corner within 20 pixels of it. There is no shadow around the window.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; all labels and the title of the window are plain; IceWM's menus are bold. How a program or the user switches
fonts is described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **The source:** only Debian 3.1 was measured, with IceWM 1.2.20+21pre1, its theme icedesert and
  the font Bitstream Vera Sans. IceWM has many themes, which look quite different, and its later
  releases take another one.
- **Dark variant:** the theme has none. IceWM takes other colors from its settings, and the shades
  of them were measured; the dark colors here are chosen, and those of the title bar too, which is
  made of pictures there.
- **Accent:** the theme has a tan and a sand. Here the system's accent takes the place of both.
- **Title bar:** the original is made of pictures; here its rows are calculated. The colors differ
  by at most 2 of 255. A pixel beside the cross of the button that closes, which is a shade off in
  the picture, is left out, and all pressed buttons have the same color inside.
- **Window menu:** IceWM shows the window's icon at the left end of the title bar, and a click on
  it opens the window's menu. NewGUI does not know such a button. Here the title begins there.
- **Maximized windows** have the same sign as others. The sign of the original was not measured.
- **Color of the dots:** the original inverts what lies below, which gives `#232626`. Here the
  dots have the color of the text.
- **Focus of a list** is dots inside its edge, because NewGUI does not draw one around the row. In
  IceWM the dots are around the icon and the title in the row.
- **Check boxes, radio buttons, tabs, sliders, switches, progress bars, spinners, drop-downs,
  groups and titles of columns** have no model in IceWM. They are of its own parts, but designed
  here.
- **Default button:** IceWM does not mark it. Here it has a black line around it.
- **The dots of the focus in a drop-down** lie a pixel from its edge, nearer than in a button:
  NewGUI puts a bar into it that covers what is further inside.
- **Text fields:** the one in IceWM's task bar has no edge. Here they are sunk, so that one finds
  them in a window.
- **Buttons that are on** follow those of the task bar, whose label is bold too. Here it is plain.
- **Menus** have bold text in IceWM. Here they have the font of the other controls.
- **Chosen items of a menu:** in IceWM the text and the arrow move down a pixel, the text to the
  right too. Here they stay, the arrow where it is in a chosen item.
- **Submenus of programs** have a rule before their arrow if a click on the item itself does
  something. NewGUI has no such items.
- **Buttons of a scroll bar** are 14 × 14. In IceWM they are 15 long.
- **Arrows of a scroll bar** are gray only if there is nothing to scroll. In IceWM each is gray
  when its end is reached: NewGUI does not tell the look.
- **Pressed buttons of a scroll bar:** IceWM does not paint all of the pressed button anew, so
  that a few pixels of the other state stay. They are not drawn here.
- **Sliders:** the part before the value is colored only if the program gives a color for it.
- **Chosen text** has the accent behind it, or a pale tone of it if the text could not be read on
  it. IceWM has a gray, `#808080`, for it.
- **Progress bars** without a known end do not move: a look gets no course of time.
- **Bars in the cells of a list** have a pale tone of the accent, since NewGUI writes text over
  them.
- **Links** are blue, violet once visited, and lighter in dark colors. IceWM has none.
- **Invalid text field** has a red line, `#B00020`, or `#FF8A8A` in dark colors. IceWM has no
  color for it.

## Measuring again {#measuring}

`libicewmlook/tools/measure/` holds what the values were measured with: a container with packages
of Debian 3.1, `controls.py`, which opens IceWM's menus, dialogs and lists, `mouse.py`, which
moves the mouse, and the scripts that start them without a screen or a network. The packages come
from Debian's archive; `SHA256` has the checksum of each. IceWM is under the GNU Lesser General
Public License, and its themes come with it. The repository contains nothing of them.

```sh
cd libicewmlook/tools/measure
docker build -t icewm-measure .        # downloads the packages
./run.sh ~/measure > ~/measure.txt    # needs Python with Pillow
```

The text shows the parts of the pictures the values were read from, a character for each pixel,
with the colors below. Most patterns in the look's tests are such parts. The pictures of two runs
differ only in the clock and the meters of the task bar and in whether its text cursor is shown;
no value was read there.
