# The look Fusion

`libfusionlook` draws NewGUI's controls and window frames after Fusion, the style of Qt
that looks the same on every system: light gray surfaces with a slight gradient, gray
lines with round corners, and blue for what is chosen. Its ID is `fusion`, its display
name "Fusion". It needs only the core drawing profile (conformance level C1), so it runs
on every backend of NewGUI.

**Typical operating system:** none of its own. Programs made with Qt can have this look
on every system, and often do where the desktop brings no style for Qt.

![NewGUI's gallery in the look Fusion: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-fusion-light.png)

The values below were measured in Qt 6.10, from the pixels of a small program that has
the style draw its controls, menus and windows, in light and in dark colors, and from the
colors and sizes Qt gives by name at run time. The code is written from these numbers. It
contains no code, image or font of Qt: the signs are drawn from lines. The name says what
the look was measured from. The look is not made by those who make Qt, and differs from
their style [in many places](#differences).

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libfusionlook_plugin`,
the file `ngui-look-fusion.so` and the look `fusion`.

## Surfaces {#surfaces}

A button is a box with a line of 1 and corners of 2. Inside the line is a lighter one, and
in that a gradient that ends a little darker than it begins. Drop-downs, thumbs of
sliders, the buttons of a spinner and titles of columns are made the same way.

| State | A button |
| --- | --- |
| At rest | the gradient |
| Default button | a blue line, and a little blue in the gradient |
| With the focus | a blue line |
| Under the mouse | a lighter gradient |
| Pressed or on | one darker color |
| Disabled | a lighter line and gray text |

Text fields and check boxes are white, with a darker first row inside the line. A text
field with the focus has a blue line with a light blue one inside it. What is filled, such
as the part of a progress bar that is done, is a blue gradient in a darker line.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, disabled text fields | `#EFEFEF` | `#323232` |
| Lists, text fields | `#FFFFFF` | `#242424` |
| Menus | `#FFFFFF` | `#272727` |
| Text | `#000000` | `#F0F0F0` |
| Disabled text | `#BEBEBE` | `#828282` |
| Lines of controls | `#ABABAB` | `#242424` |
| Gradient of a button | `#FDFDFD` to `#EDEDED` | `#464646` to `#3B3B3B` |
| Pressed button | `#DBDBDB` | `#373737` |
| Chosen tab and its page | `#FBFBFB` | `#3E3E3E` |
| What is chosen, title bar | `#308CC6` | `#308CC6` |
| Line of the focus and around what is chosen | `#26709E` | `#26709E` |
| Line of the title bar | `#1B4E6E` | `#1B4E6E` |
| Line of the title bar without the focus | `#989898` | `#202020` |
| Tool tips | `#FFFFDC` | `#FFFFDC` |

The accent of the system takes the place of the blue everywhere, with darker lines made
from it; the text on it is black or white, whichever can be read. The other tones are made
from those in the table by the same rules in both schemes.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use, rounded to
whole pixels; lines, corners, scroll bars and window frames do not.

| Part | Size |
| --- | --- |
| Button | 22 high |
| Text field, drop-down | 22 high, or what the text needs |
| Triangle of a drop-down | 8 × 4 |
| Check box, radio button | 14; the dot 6 |
| Slider | a track of 5; the thumb 13 × 13 |
| Marks of a slider | 4 |
| Progress bar | 20 high |
| Switch | 32 × 16 |
| Tab bar | 26 high; the chosen tab is 2 higher than the others |
| Menu | text 28 from the edge, a box of 14 before it |
| Titles of columns | at least 22 high |
| Scroll bar | 14, triangles of 8 × 4 |
| Handle of a split view | 6 dots of 2 × 2 |
| Window frame | 4 |
| Title bar | 24, with its lines |
| Buttons of a window | 18 × 18, 2 apart, 3 from the top and 6 from the side |

## Window frame {#frame}

The system draws the frame of a program's windows, not Qt. But Fusion has a frame for
windows inside a window, and the look has that one. The title bar has two round corners
and a gradient of the blue inside a darker line; the title stands in the middle of what
the buttons leave. At the right end are the buttons that minimize, maximize and close,
each a box with round corners; pressed, it becomes darker. What would do nothing is left
out; floating windows have the button that closes alone. Without the focus the title bar
is light gray, or dark gray in dark colors. At the sides and below, the frame is a line
and the window's color. The frame and the upper 3 rows of the title bar resize the window,
by the corner within 16 pixels of it. Dialogs without a title bar have the frame all
around, other windows without one a line.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; all labels are plain. How a program or the user switches fonts is
described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **The source:** only Qt 6.10.2 with the font DejaVu Sans was measured, on X11. Other
  versions may differ. The colors are those Fusion has where no desktop names others.
- **Accent:** it takes the place of the blue. In Qt a desktop can set any color of the
  palette, and the accent is a color of its own.
- **Text on the blue** is white in the dark variant too, where Fusion has `#F0F0F0`.
- **Focus of check boxes and radio buttons** is their blue line only. Fusion also draws a
  light blue box around the label.
- **Focus of a tab** is a light blue box around the label. No sign of it was seen in Fusion.
- **Text of a drop-down** stands about a pixel below the middle. NewGUI places it like an
  item of a menu.
- **Spinners** have their buttons side by side, with NewGUI's signs. In Fusion they are
  above each other, with triangles.
- **Sliders:** the part before the value is filled only if the program gives a color for
  it.
- **Progress bars** without a known end do not move: a look gets no course of time.
- **Groups** have their title in the upper line, where NewGUI puts it. In Fusion it stands
  above the box.
- **Tabs** stay in one row, without the arrows Fusion shows when they do not fit.
- **Titles of columns** turn darker when pressed. In Fusion they do not change.
- **Tool bars** have the window's color. Fusion draws a gradient with a line below it.
- **Window's menu:** Fusion has the program's icon at the left end of the title bar, which
  opens it. NewGUI knows no button for it.
- **Buttons of a window** do not change under the mouse, and the title has no shadow.
- **Line between items of a menu** is NewGUI's.
- **Radio items of a menu** have a box with a check mark like the others: NewGUI does not
  tell the look which of the two an item is.
- **Switches** have no model in Fusion: a track with a button in it.
- **Invalid text field** has a red line, `#B00020`, or `#FF8A8A` in dark colors. Fusion has
  no color for it.

## Measuring again {#measuring}

`libfusionlook/tools/measure/` holds what the values were measured with: a container with
Qt and its Python binding, `controls.py`, which has Fusion draw its controls and windows,
and the scripts that start it without a screen or a network. Qt is a package of Ubuntu,
under the GNU Lesser General Public License, and PyQt under the GNU General Public License.
The repository contains nothing of them.

```sh
cd libfusionlook/tools/measure
docker build -t fusion-measure .        # one to two minutes
./run.sh ~/measure > ~/measure.txt      # needs Python with Pillow
```

It takes a few seconds. The text shows the parts of the pictures the values were read
from, a character for each pixel, with the colors below; `names.txt` beside the pictures
has Qt's names of its colors and sizes.
