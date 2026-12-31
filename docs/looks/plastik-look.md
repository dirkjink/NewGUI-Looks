# The look Plastik

`libplastiklook` draws NewGUI's controls and window frames after Plastik, a style of
KDE 3: light gray surfaces with a soft gradient, a light and a dark line at their edges,
crosses as check marks, and blue for what is chosen and for the window's frame. Its ID is
`plastik`, its display name "Plastik". It needs only the core drawing profile (conformance
level C1), so it runs on every backend of NewGUI.

**Typical operating system:** Linux and the BSDs with KDE 3. KDE 3.5 draws its controls
and windows so where no other style is set.

![NewGUI's gallery in the look Plastik: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-plastik-light.png)

The values below were measured in KDE 3.5, from the pixels of a small program that shows
KDE's controls, menus and windows in every state, once in the colors of KDE's scheme
"Plastik" and once in those of its scheme "Dark Blue". The code is written from these
numbers. It contains no code, image or font of KDE: the signs are drawn from lines. The
name says what the look was measured from. The look is not made by those who make KDE, and
differs from their style [in many places](#differences).

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libplastiklook_plugin`,
the file `ngui-look-plastik.so` and the look `plastik`.

## Surfaces {#surfaces}

A button is a box with a gray line of 1 and round corners. Inside the line the first row
is lighter and the last one darker than the gradient between them. Drop-downs, thumbs,
tabs, the buttons of a spinner and titles of columns are made the same way.

| State | A button |
| --- | --- |
| At rest | a gradient that gets darker downwards |
| Under the mouse | two blue rows above and two below |
| Pressed or on | darker, with a gradient that gets lighter downwards |
| With the focus | a dotted line 4 inside the edge |
| Default button | one more, darker line around it |
| Disabled | almost the window's color, a lighter line, and gray text with a light copy below it |

Text fields have a darker line inside the outer one above and at the left, and a lighter one
below and at the right; with the focus both are blue. The box of a check box gets darker
downwards and has a blue ring under the mouse; between on and off it has four lines instead
of the cross. The part of a progress bar that is done is a blue surface with stripes 10
wide. The thumb of a slider ends in a tip below its two dots.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, chosen tab and its page | `#EFEFEF` | `#426794` |
| Lists, text fields | `#FFFFFF` | `#002A4E` |
| Menus | `#FAFAFA` | `#456C9B` |
| Text | `#000000` | `#FFFFFF` |
| Disabled text | `#C7C7C7` | `#37567B` |
| Surfaces of controls | `#DDDFE4` | `#426794` |
| Gradient of a button | `#E3E5EB` to `#D3D5DA` | `#426997` to `#3D618C` |
| Pressed button | `#B9BBBF` to `#BFC2C5` | `#36557A` to `#37577E` |
| Lines of controls | `#919294` | `#29425F` |
| Lines of groups and pages | `#898989` | `#253B56` |
| Crosses and dots | `#323232` | `#889097` |
| What is chosen | `#678DB2` | `#5CB3FF`, with black text |
| Line of the focus | `#809FBD` | `#55A3EA` |
| Title bar and frame | `#418EDC` | `#416594` |
| The same without the focus | `#9DAABA` | `#426794` |

The accent of the system takes the place of the blue everywhere, in the title bar and the
frame too; the text on it is black or white, whichever can be read. The other tones are made
from those in the table by the same rules in both schemes.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use, rounded to
whole pixels; lines, corners, scroll bars and window frames do not.

| Part | Size |
| --- | --- |
| Button | 24 high |
| Text field, drop-down | 22 high, or what the text needs |
| Arrow of a drop-down | 18 wide, behind a line |
| Check box, radio button | 13; the cross 9, the dot 7 |
| Slider | a groove of 4; the thumb 11 × 15 |
| Marks of a slider | 6 |
| Progress bar | 23 high |
| Tab bar | 26 high; the chosen tab is 3 higher than the others |
| Box of a tree's row | 9 × 9 |
| Scroll bar | 16 |
| Handle of a split view | 10 dots of 2 × 2, 5 apart |
| Window frame | 4 |
| Title bar | 27, with its lines |
| Buttons of a window | 21 × 21, 1 apart, 4 from the top and 2 from the content's side |

## Window frame {#frame}

The frame is the one KDE's window manager draws with the style of the same name. The title
bar is blue, dark in its upper rows and lighter downwards; the title stands at the left,
bold and with a shadow. At the right end are the buttons that minimize, maximize and close,
each a lighter box with a white sign; pressed, it becomes darker. What would do nothing is
left out; floating windows have the button that closes alone. Without the focus the title
bar and the frame are gray, or as blue as the window in dark colors. At the sides and below,
the frame is 4 lines of the same color. The frame and the upper 3 rows of the title bar
resize the window, by the corner within 16 pixels of it. Dialogs without a title bar have the
frame all around, other windows without one a line.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; all labels are plain. How a program or the user switches fonts is
described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **The source:** only KDE 3.5.10 with its window manager 3.5.9 and the font DejaVu Sans was
  measured, as Debian 5 has them. Other versions may differ.
- **Dark variant:** Plastik has no dark colors of its own. Those here are KDE's scheme
  "Dark Blue" drawn by Plastik.
- **Accent:** it takes the place of the blue of what is chosen, of the title bar and of the
  frame. In KDE these are colors of their own.
- **Focus of check boxes, radio buttons and sliders** is a blue line around the box or the
  thumb. KDE draws dots around the label, or around the whole slider.
- **Text of a drop-down** stands about a pixel below the middle. NewGUI places it like an
  item of a menu.
- **Spinners** have their buttons side by side, with NewGUI's signs. In KDE they are above
  each other, with triangles.
- **Sliders:** the part before the value is filled only if the program gives a color for
  it. KDE never fills it.
- **Scroll bars** have one button at each end. KDE has a second one that scrolls up at the
  lower end.
- **Trough of a scroll bar:** every other pixel is white in KDE. Here it has the mean of the
  two colors.
- **Trees** have no dotted lines between their rows, and every second row has no color of
  its own.
- **Progress bars** without a known end do not move: a look gets no course of time.
- **Tool bars** have no handle of dots at the left.
- **Line between items of a menu** is NewGUI's.
- **Radio items of a menu** have a box with a cross like the others: NewGUI does not tell
  the look which of the two an item is.
- **Window's menu:** KDE has the program's icon at the left end of the title bar, which opens
  it. NewGUI knows no button for it, nor for the "?" of KDE's dialogs.
- **Pressed buttons of a window** were not measured. They are as much darker than the bar as
  the others are lighter. Under the mouse they do not change.
- **Switches** have no model in KDE 3: a track with a button in it.
- **Invalid text field** has a red line, `#B00020`, or `#FF8A8A` in dark colors. KDE has no
  color for it.

## Measuring again {#measuring}

`libplastiklook/tools/measure/` holds what the values were measured with: a container with
KDE 3.5 and its Python binding, `controls.py`, which shows KDE's controls and windows, and
the scripts that start it without a screen or a network. All of it comes from the archive of
Debian 5. KDE's libraries are under the GNU Lesser General Public License and other free
licenses, Qt 3 and its Python binding under the GNU General Public License. The repository
contains nothing of them.

```sh
cd libplastiklook/tools/measure
docker build -t plastik-measure .        # one to two minutes
./run.sh ~/measure > ~/measure.txt       # needs Python with Pillow
```

It takes about ten seconds. The text shows the parts of the pictures the values were read
from, a character for each pixel, with the colors below; `names.txt` beside the pictures
has KDE's names of its colors and the sizes its controls ask for.
