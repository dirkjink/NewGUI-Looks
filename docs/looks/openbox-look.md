# The look Openbox

`libopenboxlook` draws NewGUI's controls and window frames after Openbox, a
window manager for the X Window System, in its theme TheBear: blue title bars
that get darker downwards, with white signs and a title that casts a shadow, a
narrow handle below each window, and light gray menus with a raised edge. Its ID
is `openbox`, its display name "Openbox". It needs only the core drawing profile
(conformance level C1), so it runs on every backend of NewGUI.

**Typical operating system:** Linux and BSD with the window manager Openbox
instead of a desktop, such as Debian 3.1, in which it was measured.

![NewGUI's gallery in the look Openbox: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-openbox-light.png)

The values below were measured in Debian 3.1, with Openbox 3.2 as it starts
there, from the pixels of its window frames and menus: at rest, under the mouse
and pressed, with and without the focus. The code is written from these numbers.
It contains no code, theme, image or font of Openbox. The look is not made by
those who made Openbox, and differs from it [in many places](#differences).

A window manager has no controls: what is inside a window is up to each program.
Buttons, lists, sliders and the like are therefore **designed here**, from the
surfaces, lines and signs of the parts that were measured.

How to see the look in NewGUI's gallery, and why icons of buttons can be missing
with a plugin, is the same as for [the Yaru look](yaru-look.md#gallery); the
target is `libopenboxlook_plugin`, the file `ngui-look-openbox.so` and the look
`openbox`.

## Surfaces {#surfaces}

| Surface | Colors | Where |
| --- | --- | --- |
| Panel | `#E6E6E6`, with an edge of `#FFFFFF` above and at the left and one of `#ACACAC` on the other sides | menus; here also buttons, handles, menu bars |
| Pressed | `#4C59A6`, with an edge of `#39427C` above and at the left and one of `#7285F9` on the other sides | pressed buttons |
| Blue title | `#6375CE`, down to `#4A5194` | the title bar of the active window; here also what is on, the chosen tab, progress bars |
| Gray title | `#E1E1E1`, down to `#A5A2A5` | the other title bars; here also titles of columns and tabs |
| Chosen | `#4A5194`, down to `#5A71C5`: lighter downwards | the chosen item of a menu; here also the chosen row of a list |
| Handle | `#E6E6E6`, down to `#CDCAC7` | below windows without the focus; here also the groove of a slider and between two views |

A line, one pixel wide in `#222222`, goes around each. Text and signs on blue
are `#F2F2F9`.

## Controls {#controls}

| State | A button |
| --- | --- |
| At rest, under the mouse | a panel, with a black label |
| Disabled | the same, with a gray label |
| Pressed | the pressed surface, with a light label that stays where it is |
| On | the blue title, with a light label |
| On, disabled | gray, with a gray label |
| With the focus | a line inside the other one, dark blue, on a button that is on or pressed in the color of its label |
| Default button | a line twice as wide |

Flat buttons, as in tool bars, show nothing of this until the mouse is over
them.

Check boxes and radio buttons are white fields. On they are blue, with the sign
of the button that closes a window, or with a dot; what is neither on nor off
has the sign of the button that minimizes. Text fields and lists are white
boxes. With the focus a blue line lies inside a text field; that of a list is
blue itself. With nothing to scroll only the lane of a scroll bar is left.

In menus the chosen item goes from side to side, over the edges of the panel.
All arrows are that of a submenu, 4 × 7. The mark of an item is a cross in the
color of its label.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows | `#E6E6E6` | `#2E2F36` |
| Panel, with its light and its dark edge | `#E6E6E6`, `#FFFFFF`, `#ACACAC` | `#3C3D45`, `#5E5F69`, `#292A30` |
| Gray title, above and below | `#E1E1E1`, `#A5A2A5` | `#56575F`, `#36373E` |
| Title without the focus | `#FFFFFF` | `#C4C5CD` |
| Lines | `#222222` | `#101014` |
| Text, arrows | `#000000` | `#E8E8EE` |
| Disabled text | `#737573` | `#92939B` |
| Lists, text fields | `#FFFFFF` | `#1F2025` |
| Lanes of scroll bars, switches that are off | `#CDCAC7` | `#26272C` |
| Around groups | `#A5A2A5` | `#5E5F69` |
| Line of the focus | `#4A5194` | `#9AA5DF` |

The blues are the same in both. The light colors are those of the theme, but
that of lists and text fields and the use of the others for controls are chosen,
as are all of the dark ones.

The accent of the system takes the place of the upper end of the blue title. The
other blues are calculated from it, as far from it as measured: 0.73 of it
below, 0.78 for what is pressed. Text on a light one is black.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use,
rounded to whole pixels; lines, scroll bars and window frames do not.

| Part | Size | From |
| --- | --- | --- |
| Title bar | 15, between two lines | measured |
| Buttons of a window | 11 × 11, two pixels from each other and from the edges; the signs 7 × 7 | measured |
| Handle below the window | 3, between two lines; its ends 22 long | measured |
| Item of a menu | a line of the font, and 4 | measured |
| Its label | 18 from the left | chosen |
| Button, drop-down, text field | a line of the font, and 8 | chosen |
| Check box, radio button | 13; the cross 7 × 7, the dot 5 × 5 | chosen |
| Slider | the groove 5 high, the handle 11 × 18 | chosen |
| Switch | 36 × 16 | chosen |
| Progress bar | 14 high | chosen |
| Tab | a line of the font, and 6, above the line of the page | chosen |
| Titles of columns | 18 | chosen |
| Scroll bar | 16 | chosen |

## Window frame {#frame}

A line goes around the window, and one parts the title bar from the content. The
title is bold and stands in the middle of the room beside the buttons. With the
focus it has a shadow, three quarters black, a pixel to the lower right.

At the right are the buttons that minimize, maximize and close. At rest only
their signs can be seen, white on the title bar. A pressed one has the pressed
surface behind its sign, also in a window without the focus. The mouse alone
changes nothing.

Below the content lies the handle. Two lines part its ends from its middle: the
ends resize the window in both directions, the middle moves it, as the title bar
does. A window that cannot be resized has a handle without these lines, and no
button that maximizes. Windows without a title bar have the line and the handle
alone. There is no shadow around the window.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; labels are plain, titles of windows bold. How a program or the user
switches fonts is described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **Controls** have no model, as said above: only the frames and the menus are
  Openbox's.
- **The theme:** only TheBear was measured, with Openbox 3.2 of Debian 3.1. Four
  others come with it, and later versions start with other ones; they look
  different.
- **The font:** the theme writes titles in Bitstream Vera Sans at 9 pixels and
  menus at 10. Here it is the font of the program; the title bar keeps its
  measured height.
- **The button at the left** shows the icon of the program and opens the menu of
  the window. NewGUI has no such button; the title is therefore in the middle of
  a wider room.
- **A maximized window** has another sign on its button and no handle in the
  original. NewGUI does not tell the frame that a window is maximized, so
  nothing changes here.
- **A window that cannot be resized** keeps the button that maximizes in the
  original, with a light line around it. Here it is missing.
- **The upper corners** resize the window in the original. Here they do not: the
  title bar moves the window from end to end.
- **Double clicks and the other buttons of the mouse** roll the window up, lower
  it or open its menu in the original. NewGUI does not know this.
- **Titles of menus:** Openbox's menus can have one, in blue. NewGUI's menus
  have none.
- **The mark of a menu's item:** Openbox shows the signs of the window's buttons
  before the commands that do the same. Here the cross marks what is on.
- **The line between items** is black in Openbox. Here it is NewGUI's own.
- **Focus of controls:** the theme has none. The line of the focus is chosen.
- **Dark variant:** the theme has none. The dark colors here are chosen; the
  blues stay.
- **Accent:** the theme has fixed colors. Here the blue follows the system's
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

`libopenboxlook/tools/measure/` holds what the values were measured with: a
container with packages of Debian 3.1, `controls.py`, which opens windows and
menus, moves the mouse and takes the pictures, and the scripts that start it
without a screen or a network. The packages come from Debian's archive; `SHA256`
has the checksum of each. Openbox is under the GNU General Public License. The
repository contains nothing of it.

```sh
cd libopenboxlook/tools/measure
docker build -t openbox-measure .            # downloads the packages
./run.sh ~/measure > ~/measure.txt          # needs Python with Pillow
```

The text shows the parts of the pictures the values were read from, a character
for each pixel, with the colors below. The pixels of window frames, signs and
menus in the look's tests are from these pictures.
