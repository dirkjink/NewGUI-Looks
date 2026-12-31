# The look Keramik

`libkeramiklook` draws NewGUI's controls and window frames after Keramik, a style of
KDE 3: controls that shine like glazed clay and cast a shadow, light blue thumbs and
progress bars, crosses as check marks, and the title of a window in a bubble that rises
above its title bar. Its ID is `keramik`, its display name "Keramik". It needs only the
core drawing profile (conformance level C1), so it runs on every backend of NewGUI.

**Typical operating system:** Linux and the BSDs with KDE 3. [KDE 3.1 introduced it as the
new style of its windows](https://kde.org/info/1-2-3/3.1/feature_guide_5.html); KDE 3.5
has it to choose, beside [Plastik](plastik-look.md).

![NewGUI's gallery in the look Keramik: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-keramik-light.png)

The values below were measured in KDE 3.5, from the pixels of a small program that shows
KDE's controls, menus and windows in every state, once in the colors of KDE's scheme
"Keramik" and once in those of its scheme "Dark Blue". The code is written from these
numbers. It contains no code, image or font of KDE: where Keramik colors pictures, the look
draws gradients, and its signs are drawn from lines. The name says what the look was
measured from. The look is not made by those who make KDE, and differs from their style
[in many places](#differences).

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libkeramiklook_plugin`,
the file `ngui-look-keramik.so` and the look `keramik`.

## Surfaces {#surfaces}

Every tone of a surface is a part of its color and a part of white, with the same two
numbers in light and in dark colors. A button at rest, for example, has 0.71 of its color
and 0.35 of white where it is brightest, and 0.92 and 0.01 in its lower third. The look has
these numbers for each kind of surface and makes gradients from them; the measured rows of
a button and the drawn ones differ by at most 8 of 255 in the rows its tests compare.

| State | A button |
| --- | --- |
| At rest | brightest in its fifth row, darker downwards, over a dark line; darker hollows along its two sides; a shadow of 2 below and at the right |
| Under the mouse | a darker second row and a broader bright part |
| Pressed or on | lighter in its lower part, with a shadow of 1 |
| With the focus | a dotted line 3 inside the edge |
| Default button | in a hollow of 3 that is dark above and white below |
| Disabled | less color, and gray in the place of white; gray text with a light copy below it |

Drop-downs are such buttons, with three lines and an arrow under a bar at the right end.
Check boxes, radio buttons, grooves and thumbs of sliders are raised in the same way. Text
fields, lists and progress bars lie deeper: a dark line above and at the left, a light one
below and at the right. The focus does not change them. The thumb of a scroll bar moves in
a white trough and has lines across its middle when it is 40 long or longer. Only buttons
and drop-downs answer the mouse above them.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows | `#EAE9E8` | `#426794` |
| Lists, text fields | `#FFFFFF` | `#002A4E` |
| Menus | `#F5F4F3` | `#456C9B` |
| Text, crosses and dots | `#000000` | `#FFFFFF`, crosses and dots `#000000` |
| Disabled text | `#C3C2C1` | `#37567B` |
| What buttons are colored with | `#E6F0F9` | `#426794` |
| Button, brightest and lower part | `#FBFFFF` and `#D5DEE6` | `#87A1C1` and `#3E608A` |
| The same pressed | `#FEFFFF` and `#E8F1F8` | `#8CA6C5` and `#6280A5` |
| The same disabled | `#E4EAEF` and `#D4DBE2` | `#4F627A` and `#435D7C` |
| Lines of fields, groups and menus | `#535352` | `#162231` |
| The light lines beside them | `#FFFFFF` | `#5788C3` |
| What is chosen, thumbs, progress | `#A9D1FF`, with black text | `#5CB3FF`, with black text |
| Title bar and frame | `#3E91EB` | `#416594` |
| The same without the focus | `#AFD6FF` | `#426794` |

The accent of the system takes the place of the blue everywhere, in the title bar and the
frame too; the text on it is black or white, whichever can be read.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use, rounded to
whole pixels; lines, corners, scroll bars and window frames do not.

| Part | Size |
| --- | --- |
| Button, drop-down | 28 high: 24, the shadow of 2, and a row free above and below |
| Text field | 20 high, or what the text needs |
| Sign of a drop-down | 28 wide |
| Check box, radio button | 15, and the shadow; the cross 8, the dot 5 |
| Slider | a groove of 11; the thumb 11 × 17, both with a shadow |
| Marks of a slider | 7 |
| Progress bar | 23 high |
| Tab bar | 25 high; the chosen tab is 3 higher than the others |
| Box of a tree's row | 9 × 9 |
| Scroll bar | 16 |
| Handle of a split view | 6 |
| Window frame | 4 at the sides, 8 below |
| Title bar | 27, and 3 above it for the bubble |
| Buttons of a window | 16 × 15, 5 apart, 5 from the top and from the content's side |

## Window frame {#frame}

The frame is the one KDE's window manager draws with the decoration of the same name. The
title bar is blue and gets darker downwards under a light line. The title stands in a
bubble with a light line around it, bold and with a shadow; in the active window the bubble
rises 3 pixels above the bar, in the others it stays inside. At the right end are the buttons
that minimize, maximize and close, each a nearly white box with a black sign, whatever the
color of the bar; pressed, it becomes darker. What would do nothing is left out; floating
windows have the button that closes alone. Without the focus the title bar and the frame are
light blue, or as blue as the window in dark colors. A title bar without room for the
title shows no bubble.

The frame and the upper 5 rows resize the window, by the corner within 16 pixels of it. The
room beside the bubble belongs to the window but shows what is behind it. Dialogs without a
title bar have the frame all around, other windows without one a line.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; all labels are plain. How a program or the user switches fonts is
described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **The source:** only KDE 3.5.10 with its window manager 3.5.9 and the font DejaVu Sans was
  measured, as Debian 5 has them. Other versions may differ.
- **Dark variant:** Keramik has no dark colors of its own. Those here are KDE's scheme
  "Dark Blue" drawn by Keramik.
- **Accent:** it takes the place of the blue of what is chosen, of the title bar and of the
  frame. In KDE these are colors of their own.
- **Gradients** have up to four tones and two lines at each end in the place of Keramik's
  pictures. Fine changes between two rows and in the corners are missing.
- **Focus of check boxes and radio buttons** is a dotted line on the edge of the box. KDE
  draws it around the label.
- **Text of a drop-down** stands about a pixel below the middle. NewGUI places it like an
  item of a menu.
- **Spinners** have their buttons side by side, with NewGUI's signs. In KDE they are above
  each other in one surface, with triangles.
- **Sliders:** the part before the value is colored only if the program gives a color for
  it. KDE never colors it.
- **Scroll bars** have one button at each end. KDE has a second one that scrolls up at the
  lower end.
- **Trees** have no dotted lines between their rows, and every second row has no color of
  its own.
- **Progress bars** without a known end do not move: a look gets no course of time.
- **Tool bars** have no handle of lines at the left and no surface of their own.
- **Line between items of a menu** is NewGUI's.
- **Radio items of a menu** have a box with a tick like the others: NewGUI does not tell
  the look which of the two an item is.
- **Window's menu:** KDE has a round button at the left end of the title bar, which opens
  it. NewGUI knows no button for it, nor for the "?" of KDE's dialogs; the bubble begins
  further to the left.
- **Grip of a window:** KDE's status bar has slanting lines in the lower right corner, by
  which one resizes the window. Here the frame alone does.
- **Pressed buttons of a window** were not measured. Under the mouse they do not change.
- **Switches** have no model in KDE 3: a slider with two places.
- **Invalid text field** has a red line, `#B00020`, or `#FF8A8A` in dark colors. KDE has no
  color for it.

## Measuring again {#measuring}

`libkeramiklook/tools/measure/` holds what the values were measured with: a container with
KDE 3.5 and its Python binding, `controls.py`, which shows KDE's controls and windows, and
the scripts that start it without a screen or a network. All of it comes from the archive of
Debian 5. KDE's libraries are under the GNU Lesser General Public License and other free
licenses, Qt 3 and its Python binding under the GNU General Public License. The repository
contains nothing of them.

```sh
cd libkeramiklook/tools/measure
docker build -t keramik-measure .        # one to two minutes
./run.sh ~/measure > ~/measure.txt       # needs Python with Pillow
```

It takes about ten seconds. The text shows the parts of the pictures the values were read
from, a character for each pixel, with the colors below; `names.txt` beside the pictures
has KDE's names of its colors and the sizes its controls ask for.
