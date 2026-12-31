# The look Esco

`libescolook` draws NewGUI's controls and window frames after Esco, a theme of
the window manager Metacity: a frame in the accent with a light and a dark edge,
and the title on a white tab with a slanted side. Its ID is `esco`, its display
name "Esco". It needs only the core drawing profile (conformance level C1), so
it runs on every backend of NewGUI.

**Typical operating system:** Linux and BSD with GNOME 2, whose window manager
Metacity is, such as Debian 3.1, in which it was measured. Esco is one of the
themes that come with Metacity, not the one GNOME starts with.

![NewGUI's gallery in the look Esco: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-esco-light.png)

The values below were measured in Debian 3.1, with Metacity 2.8.8 and the
default colors of GTK 2, from the pixels of its window frames: at rest, under
the mouse and pressed, with and without the focus, with a second accent and with
dark colors. The code is written from these numbers. It contains no code, theme
file, image or font of Metacity. The look is not made by those who made Metacity
or Esco, and differs from the original [in many places](#differences).

A theme of Metacity is about window frames and nothing else. All controls are
**designed here**, from the surfaces, lines and signs of these frames.

How to see the look in NewGUI's gallery, and why icons of buttons can be missing
with a plugin, is the same as for [the Yaru look](yaru-look.md#gallery); the
target is `libescolook_plugin`, the file `ngui-look-esco.so` and the look
`esco`.

## Surfaces {#surfaces}

| Surface | Color | Edge above and at the left | Edge below and at the right | Where |
| --- | --- | --- | --- | --- |
| Title bar | `#5B89B1` at the top to `#3A4956` at the bottom | – | – | the active window; here also what is chosen or on, and progress bars |
| Frame | `#4B6983` | `#5B89B1` | `#3A4956` | the active window; here also the handles of scroll bars and sliders, and splitters |
| Raised button | `#EEEBE7` | `#FFFFFF` | `#AFA699`, then black | a button of a window under the mouse; here every button under it |
| Pressed button | `#C4C2BD` | `#8C8982`, then black | `#FBFBFA` | a button of a window; here every one |
| Button at rest | `#DCDAD5` | `#FFFFFF` | `#AFA699` | chosen here |
| Tab | `#FFFFFF` | black | black | behind the title; here the chosen tab |

The two blues of the edges are the accent with its lightness and its saturation
times 1.3 and times 0.7. That is how GTK 2 makes lighter and darker tones, and
it fits the second accent that was measured too.

A black line, one pixel wide, goes around each control. The only corners that
are not square are those of tabs: the left one is cut off in steps of one pixel,
as at the title of a window.

## Controls {#controls}

| State | A button |
| --- | --- |
| At rest | the color of windows with a light and a dark edge, and a black label |
| Under the mouse | lighter |
| Pressed | darker, with its edges exchanged; the label stays where it is |
| Disabled | as at rest, with a gray label |
| On | the gradient of a title bar, with a white label |
| On, disabled | gray, with a light gray label |
| With the focus | a line inside the other one, blue on gray and white on blue |
| Default button | a line twice as wide |

Flat buttons, as in tool bars, show nothing of this until the mouse is over
them.

Check boxes and radio buttons are white fields; on they are blue with a white
cross or dot. The cross is that of the button that closes a window. Text fields
and lists are white boxes. With the focus a blue line lies inside a text field;
that of a list is blue itself. The arrow of a drop-down stands on a part like a
title bar. With nothing to scroll only the gray lane of a scroll bar is left.

## Menus {#menus}

Menus and menu bars have the color of windows. The chosen item and an open title
of a menu bar have the gradient of a title bar, with white text. The mark of an
item is a cross in the color of its label.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, menus | `#DCDAD5` | `#3C3C3C` |
| Accent | `#4B6983` | `#4B6983` |
| Lines of controls | `#000000` | `#000000` |
| Line around the active window and around its content | `#000000` | `#E6E6E6` |
| Line around the others | `#9E9A91` | `#2A2A2A` |
| Text, signs on buttons | `#000000` | `#E6E6E6` |
| Title of the active window, on white | `#000000` | `#000000` |
| Title and signs of the others | `#9E9A91` | `#8E8E8E` |
| Button under the mouse; its edges | `#EEEBE7`; `#FFFFFF`, `#AFA699` | `#484848`; `#5D5D5D`, `#323232` |
| Button pressed; its edges | `#C4C2BD`; `#8C8982`, `#FBFBFA` | `#303030`; `#212121`, `#3E3E3E` |
| Disabled text | `#7A766E` | `#8E8E8E` |
| What is on but disabled, grooves | `#9E9A91` | `#5C5C5C` |
| Lists, text fields | `#FFFFFF` | `#262626` |
| Chosen tab; the others | `#FFFFFF`; `#C4C2BD` | `#484848`; `#2A2A2A` |
| Lanes of scroll bars, progress bars that are not done | `#C4C2BD` | `#2A2A2A` |
| Around groups | `#9E9A91` | `#5C5C5C` |
| Line of the focus | `#4B6983` | `#5B89B1` |

The colors of windows, of their frames, titles and buttons are measured in both,
but for the title and the signs of dark windows without the focus. The others
are chosen.

The accent of the system takes the place of `#4B6983`, and its lighter and
darker tones follow. The signs in the title bar are black on a light accent.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use,
rounded to whole pixels; lines, scroll bars and window frames do not.

| Part | Size | From |
| --- | --- | --- |
| Frame of a window | 5 at the sides and below, 21 above | measured |
| Tab behind the title | 16 high with its lines; its slope 15 wide; it ends 5 before the buttons | measured |
| Title | ends 7 before the line of its tab | measured |
| Buttons of a window | 16 × 16, side by side | measured |
| Their signs | 9 × 9, that which minimizes 8 × 3 and 9 × 4 under the mouse | measured |
| Button, drop-down, text field | a line of the font, and 8 | chosen |
| Check box, radio button | 13; the cross 7 × 7, the dot 5 × 5 | chosen |
| Slider | the groove 5 high, the handle 9 × 17 | chosen |
| Switch | 32 × 15 | chosen |
| Progress bar | 13 high | chosen |
| Tab | a line of the font, and 6, above the line of the page; 7 of its corner cut off | chosen |
| Titles of columns | 18 | chosen |
| Scroll bar | 15 | chosen |
| Item of a menu | a line of the font, and 6; its label 18 from the left | chosen |

## Window frame {#frame}

From the outside to the content there are a line, one pixel in the color of
windows above and at the left, a light edge, the accent, and a line around the
content; below and at the right the dark edge takes the place of the light one.
Behind the title the accent becomes a gradient.

The title stands at the right, on a white tab that is as wide as it needs. At
its left side the tab gets wider from the top to the bottom, one pixel in each
row.

At the right end stand the white signs that minimize, maximize and close. Under
the mouse a sign becomes a raised button with a black sign and its shadow;
pressed the button is sunken. Without the focus the frame has the color of
windows, with a gray line around it, a gray title without a tab and gray signs.
The mouse changes nothing there.

The frame and the upper 3 rows of the title bar resize the window, by the corner
within 20 pixels of it. In the original this distance is between 15 and 25. The
rest of the title bar moves it. A window that cannot be resized has no button
that maximizes. Windows without a title bar have the frame all around. There is
no shadow around the window.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; labels and titles are plain. How a program or the user switches fonts
is described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **Controls**, as said above: none of them has a model. Under GNOME 2 they are
  drawn by a theme of GTK.
- **The version:** only Esco as it comes with Metacity 2.8.8 was measured, with
  the default colors of GTK 2, one more accent and one set of dark colors.
- **The button at the left**, a bent arrow that opens the menu of the window, is
  missing. NewGUI has no such button.
- **The icon of the program**, which stands before the title in the original, is
  missing. A look does not get it.
- **A title that is too long** loses its beginning in the original and keeps its
  end; here it keeps its beginning and ends in an ellipsis. The tab keeps its
  slope there, which the original leaves out.
- **A window that cannot be resized** has no button that maximizes. The original
  leaves its place empty; here the other button moves up.
- **Dialogs** have a thinner frame in the original, a lower title bar and a gray
  title. Here they have the frame of the other windows.
- **Maximized windows** have no frame at the sides in the original, and another
  sign on the button. A look is not told that a window is maximized.
- **Dark windows without the focus** have their title and signs in `#2A2A2A` on
  `#3C3C3C` in the original, which can hardly be read. Here they are lighter.
- **Focus of controls:** the theme has none. The line of the focus is chosen.
- **Pressed drop-downs:** only the part with the arrow changes, since NewGUI
  draws the label apart from it.
- **Sliders:** the part before the value is colored only if the program gives a
  color for it.
- **Progress bars** without a known end do not move: a look gets no course of
  time.
- **Bars in the cells of a list** have a pale tone of the accent, since NewGUI
  writes text over them.
- **Links** are blue, violet once visited, and lighter in dark colors. The theme
  has none.
- **Invalid text field** has a red line, `#B00020`, or `#FF8A8A` in dark colors.
  The theme has no color for it.

## Measuring again {#measuring}

`libescolook/tools/measure/` holds what the values were measured with: a
container with packages of Debian 3.1, `controls.py`, which opens windows and
takes the pictures, `mouse.py`, which moves the mouse and drags the edges, and
the scripts that start it all without a screen or a network. The packages come
from Debian's archive; `SHA256` has the checksum of each. Metacity and its
themes are under the GNU General Public License. The repository contains nothing
of them.

```sh
cd libescolook/tools/measure
docker build -t esco-measure .               # downloads the packages
./run.sh ~/measure > ~/measure.txt          # needs Python with Pillow
```

The text shows what a drag at each part of the frame did, position and size
before and after, and the parts of the pictures the values were read from, a
character for each pixel, with the colors below. The pixels of window frames in
the look's tests are from these pictures.
