# The look Nimbus

`libnimbuslook` draws NewGUI's controls and window frames after Nimbus, the look that
Java has had beside its own since Java 6: glossy light gray controls with round corners,
blue for what is chosen or on, orange progress bars, and orange, green and red buttons
in the title bar. Its ID is `nimbus`, its display name "Nimbus". It needs only the core
drawing profile (conformance level C1), so it runs on every backend of NewGUI.

**Typical operating system:** OpenSolaris and Solaris 11, whose desktop had the theme of
this name. Programs in Java can have the look on every system.

![NewGUI's gallery in the look Nimbus: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-nimbus-light.png)

The values below were measured in OpenJDK 25, from the pixels of a small program that
lets Swing draw its controls, menus and windows, and from the names and values Nimbus
gives its colors at run time. The code is written from these numbers. It contains no
code, image or font of OpenJDK or of the theme: the signs are drawn from lines. The name
says what the look was measured from. The look is not made by those who made Java,
OpenJDK or OpenSolaris, and differs from them [in many places](#differences).

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libnimbuslook_plugin`,
the file `ngui-look-nimbus.so` and the look `nimbus`.

## Surfaces {#surfaces}

A control is a box with round corners whose line is darker at its lower end. The surface
is almost white above, gets darker down to two thirds of the height, and lighter again
below. Each kind of surface has three states:

| Surface | Where | At rest, darkest | Under the mouse | Pressed |
| --- | --- | --- | --- | --- |
| Gray | buttons, drop-downs, check boxes that are off | `#D6D9DF` | `#E9ECF2` | `#A4ABB8` |
| Blue | the default button, the end of a drop-down, spinners, thumbs, check boxes that are on | `#A3B8CB` | `#B6CBDE` | `#33628C` |
| On | buttons that stay on: one gray with a shadow above | `#BEC1C7` | `#ADB0B6` | `#91959C` |

A disabled control has a third of its colors over the window's.

Around a control are 2 pixels of room. With the focus they hold a ring, which is fainter
outside; otherwise there is a shadow below the box, or a light if it is pressed or on.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, disabled controls | `#D6D9DF` | `#3C3F41` |
| Lists, text fields | `#FFFFFF` | `#2B2B2B` |
| Menus | `#EDEFF2` | `#33363A` |
| Text, signs | `#000000` | `#E6E6E6` |
| Text of menus | `#232323` | `#E6E6E6` |
| Disabled text | `#8E8F91` | `#898A8B` |
| Lines of lists and menu bars | `#9297A1` | `#5A5F66` |
| What is chosen: rows, items, titles of menus | `#39698A` | `#39698A` |
| The ring of the focus | `#73A4D1` | `#73A4D1` |
| Filled part of progress bars | `#BF6204` | `#BF6204` |
| Tool tips | `#F2F2BD` | `#4B4B3A` |
| Window frame, its line | `#2B2E33` | `#000000` |

Nimbus derives almost all its colors from a few base colors: it changes the hue, the
saturation and the brightness of a color by the same amount each. The look uses the same
rule. The accent of the system takes the place of the blue `#39698A`; the blue surfaces
and the ring of the focus are as far from it as Nimbus' are from its own. With a green
base color in Nimbus this gives what was measured there, to 2 of 255 in most places. The
orange stays, as it does in Nimbus. A very dark accent makes surfaces no darker than
black text on them allows.

Nimbus has no dark variant. With dark base colors most of its controls turn dark, but
menus, check boxes, drop-downs and tabs stay light, and light text on them cannot be
read. The look's dark colors are its own: the same rule from a darker gray, and blue
surfaces dark enough for light text.

## Sizes {#sizes}

In pixels with a font of 12 pixels, the size of Nimbus' own. Sizes of controls follow
the font in use, rounded to whole pixels; lines, scroll bars and window frames do not.

| Part | Size |
| --- | --- |
| Button | 27 high, of which the box has 23; its label 14 from the edge at the sides |
| Text field | 27 high, square; three dark rows above, the text 6 from the edge |
| Drop-down | 25 high; its blue end 16 wide, with a triangle of 7 × 5 |
| Spinner | two halves of one box; triangles of 6 × 4 |
| Check box, radio button | 18, of which the box or disk has 14 |
| Slider | a track of 5; the thumb a disk of 13 |
| Marks of a slider | 7, right at the thumb |
| Progress bar | 19 high, of which the box has 15; the filled part glows around it |
| Switch | 34 × 18 |
| Tab bar | 29 high: 3 free, the tab, and a band of 5 between two black lines |
| Group | a shadow of 4 along the inside of its edge, with corners of 5; the label above it |
| Menu | items 1 above and 2 below their text, which is 27 from the edge; the mark at 12 |
| Titles of columns | at least 20 high; a triangle of 8 × 7 when sorted |
| Handle of a tree's row | a triangle of 7 × 7 |
| Splitter | a grip of 4 × 18 between two lines |
| Scroll bar | 15; the thumb flat at the left or above and round at the other side |
| Window frame | 6 |
| Title bar | 25, with the line above and below it |
| Buttons of a window | 18 × 17, 2 apart, 4 from the top, the last flush with the content |

## Window frame {#frame}

The frame is a dark line, a light one, two of gray and two darker ones at the content.
The title bar goes from light gray to the frame's gray, with a white line above. The
title is bold and in the middle of the window. At the right end are the buttons that
minimize, maximize and close: orange, green and red, with white signs; lighter under the
mouse, darker when pressed. Without the focus the frame is lighter, its title gray and
the buttons gray until the mouse is over them. What would do nothing is left out;
floating windows have the button that closes alone. The frame resizes the window, by the
corner within 16 pixels of it. Dialogs without a title bar have the frame, other windows
without one a line.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; titles of groups and of windows are bold. The font Java brings or chooses is
not used. How a program or the user switches fonts is described for
[the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **The source:** only Java's Nimbus, in OpenJDK 25 with the fonts DejaVu, was measured.
  The theme for GTK that OpenSolaris and Solaris had is its model and may look different
  in places.
- **Gradients:** some of Nimbus' have five colors and more. NewGUI's have four at most, so
  the darkest part of a surface is a little shorter.
- **Changes of state** are immediate, as in Nimbus; its indeterminate progress bar has no
  counterpart in NewGUI.
- **Spinners** have their buttons beside the field, with a gap and round corners at both
  sides. In Nimbus they touch the field.
- **Text of a drop-down** stands a little below the middle: NewGUI places it like an item
  of a menu.
- **Selected text** keeps its color on a pale tone of the accent. In Nimbus it turns
  white.
- **Sliders:** the part before the value is filled only if the program gives a color for
  it. All marks are 7 long; in Nimbus every second can be shorter.
- **Scroll bars:** the trough ends straight at the buttons. In Nimbus the buttons reach
  around its round ends.
- **Tabs** stay in one row. Nimbus puts those that do not fit in further rows.
- **Sorted column:** its title is gray like the others. In Nimbus it is blue.
- **Trees** have the signs of the desktop's icons instead of Nimbus' folders and sheets.
- **Tool bars** have the window's color, and no grip to move them by.
- **Window's menu:** Nimbus has a button for it at the left end of the title bar. NewGUI
  knows none.
- **Maximized windows** have the same sign on their button. In Nimbus it changes: the
  look is not told of it.
- **Line between items of a menu** is NewGUI's.
- **Radio items of a menu** have a check mark like the others, where Nimbus has a diamond:
  NewGUI does not tell the look which of the two an item is.
- **Dark variant:** the colors are the look's own.
- **Switches, check boxes between on and off** have no model in Nimbus: the track of a
  slider with its thumb, which has the accent when on; a bar in the box.
- **Flat buttons** show their surface only under the mouse, as in Nimbus' tool bars.
- **Invalid text field** has a red line, `#A92E22`; **links** are blue, `#2F5CB4`, and
  purple once visited. Nimbus has no colors for them.

## Measuring again {#measuring}

`libnimbuslook/tools/measure/` holds what the values were measured with: a container
with OpenJDK, `Controls.java`, which lets Nimbus draw its controls and windows into
pictures, and the scripts that start it without a screen or a network, with Nimbus' own
colors, a green base color and dark ones. OpenJDK is a package of Ubuntu, under the GNU
General Public License with the Classpath Exception. The repository contains nothing of
it.

```sh
cd libnimbuslook/tools/measure
docker build -t nimbus-measure .       # one to two minutes
./run.sh ~/measure > ~/measure.txt     # needs Python with Pillow
```

It takes a few seconds. The text shows the parts of the pictures the values were read
from, a character for each pixel, with the colors below. Beside the pictures, which are
there four times as large too, `default.txt`, `green.txt` and `dark.txt` have the sizes
the controls ask for and Nimbus' names of its colors.
