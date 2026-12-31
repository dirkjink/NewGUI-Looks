# The look KDE 2

`libkde2look` draws NewGUI's controls and window frames after KDE 2, as it looked when nothing was
changed: gray controls with a gradient, a dark line around them and light ones in it, grooves in
everything that moves, and windows with square buttons and a pattern of dots after the title. Its ID
is `kde2`, its display name "KDE 2". It needs only the core drawing profile (conformance level C1),
so it runs on every backend of NewGUI.

**Typical operating system:** Linux with
[KDE 2](https://en.wikipedia.org/wiki/K_Desktop_Environment_2), such as Debian 3.0, in which it was
measured.

![NewGUI's gallery in the look KDE 2: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-kde2-light.png)

The values below were measured in Debian 3.0 with KDE 2.2, from the pixels of a small program that
shows KDE's controls, menus and windows in every state: in its own colors, with a green in place of
the blue, and with dark windows. The code is written from these numbers. It contains no code, image
or font of KDE or Qt. The look is not made by those who made them, and differs from the original
[in many places](#differences).

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libkde2look_plugin`,
the file `ngui-look-kde2.so` and the look `kde2`.

## Shades {#shades}

All lines and surfaces are shades of the color of windows: its brightness times or divided by a
number, rounded down. The look calculates them in the same way, so that they fit any color. They are
the same as the pixels, for light and for dark windows.

| Shade | Brightness | Light | Dark |
| --- | --- | --- | --- |
| Light line, face of check boxes | × 1.28 | `#FFFFFF` | `#4C4C4C` |
| Under the mouse, start of a gradient | × 1.1 | `#F2F2F2` | `#424242` |
| Windows | 1 | `#DCDCDC` | `#3C3C3C` |
| End of a gradient | ÷ 1.1 | `#C8C8C8` | `#363636` |
| Darker line, what is pressed | ÷ 1.2 | `#B7B7B7` | `#323232` |
| Line around controls | ÷ 2.8 | `#4E4E4E` | `#151515` |

A gradient does not depend on the size of what it fills. It takes 24 pixels, or 34 or 64 where the
surface is higher, and below it the color stays. It runs from above to below, in upright scroll bars
and thumbs from the left to the right.

## Controls {#controls}

| State | A button |
| --- | --- |
| At rest | a dark line without the pixels in the corners, in it one a bit darker than windows, in that two light ones above and at the left, and the gradient |
| Under the mouse | one light color in place of the gradient |
| Pressed or on | flat and darker, with a light line below and at the right |
| With the focus | a line of dots 4 from the edge |
| Default button | the outer line is black |
| Disabled | as at rest, with gray text and a light copy below it |

Flat buttons, as in tool bars, show nothing of this until the mouse is over them. Then they have two
light lines above and at the left, and two dark ones on the other sides.

| Control | What it looks like |
| --- | --- |
| Drop-down | the dark line, a light and a darker one in it, the gradient, and at its end a triangle; the mouse changes nothing |
| Spinner | two small buttons above each other, each with a triangle, which moves with the button |
| Check box | a sunk box with a cross; between on and off three bars |
| Radio button | the same as a circle, with a dot |
| Text field, list | sunk, with two lines at each side; the cursor alone shows the focus of a field |
| Slider | a dark groove with round ends; the thumb has three grooves across it |
| Scroll bar | a trough with the darker end of the gradient; the thumb has three grooves, and its light and dark lines change places while it is held; with nothing to scroll it takes the whole bar |
| Progress bar | a sunk line, and in it blocks of 7 × 13 in the accent, 2 apart |
| Tabs | the upper left corner is cut off; those not chosen are darker and a pixel lower |
| Title of a column | raised with two lines, with dark gray text; a sorted one has an outlined triangle that points down when the smallest value is at the top |
| Row of a tree | a box with a plus or a minus |
| Menu | raised with two lines; the chosen item is a hollow in a lighter gray, and its text stays black; a mark stands in a hollow of its own |
| Handle between two views | a narrow raised bar from end to end |

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, controls, menus | `#DCDCDC` | `#3C3C3C` |
| Lists, text fields | `#FFFFFF` | `#262626` |
| Text, marks, arrows | `#000000` | `#E6E6E6` |
| Titles of columns | `#4E4E4E` | `#E6E6E6` |
| Disabled text | `#B7B7B7` | `#808080` |
| Chosen rows, progress, title | `#547098`, with white text | the same |
| Title without the focus | `#DCDCDC`, with `#808080` | `#3C3C3C`, with `#8C8C8C` |
| Tool tips | `#FFFFDC` | `#4C4C4C` |

The accent of the system takes the place of the blue everywhere; the text on it is black or
white, whichever can be read.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use, rounded to
whole pixels; lines, scroll bars and window frames do not.

| Part | Size |
| --- | --- |
| Button | a line of the font, and 11 |
| Drop-down, text field | a line of the font, and 7 |
| Triangle of a drop-down, a scroll bar and a menu | 8 × 5 |
| Triangle of a spinner | 7 × 4 |
| Check box, radio button | 13 |
| Mark of a menu's item | 7 × 7 in a hollow 20 wide |
| Slider | a groove of 7; the thumb 18 × 16 |
| Switch | 40 × 16 |
| Progress bar | 23 high |
| Tab | a line of the font, and 9 |
| Titles of columns | 21 |
| Box of a tree's row | 9 × 9 |
| Scroll bar | 16 |
| Window frame | 4, below 8 |
| Title bar | 20 with its lines |
| Buttons of a window | 16 × 16, side by side, 3 from the upper and 4 from the right edge |

## Window frame {#frame}

The frame is the one KDE's window manager KWin draws when no other is chosen. Around it is a black
line without the pixels in the corners. The title bar has a light line and a gradient from the
accent to a tenth darker. Its color runs down for 21 pixels at the left edge beside the content. The
title is bold and white and stands at the left. From 5 pixels after it to the buttons there are
dots, three pixels apart in every fourth row, each a light one with a dark one to its lower right.

At the right end stand the buttons that minimize, maximize and close: sunk into the frame, with a
light and a dark line and a gradient, and a sign in black, in dark windows in white. The mouse alone
changes nothing. While one is held its lines change places, and the sign is gray and a pixel to the
lower right. What would do nothing is left out; the others move up.

The lower edge is 8 pixels thick and has a darker part 18 wide at each end. Without the focus the
whole edge is as dark as these, the title bar has the color of windows, the title is gray, and there
are no dots. Windows without a title bar have the frame all around.

The frame and the upper 3 rows of the title bar resize the window, by the corner within 22 pixels of
it. There is no shadow around the window.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; the title of the window is bold, all labels are plain. How a program or the user switches
fonts is described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **The source:** only Debian 3.0 was measured, with KDE 2.2.2, Qt 2.3.1 and the font Helvetica.
  KDE 2 came with other styles and window frames too; only those it starts with are drawn.
- **Dark variant:** KDE 2 has none of its own, but it draws in any color. The dark colors here are
  chosen; the shades of them follow KDE.
- **Marks and arrows of dark windows** are light. KDE's are black on dark gray.
- **Disabled text of dark windows** is lighter than in KDE, where it is darker than the window.
- **Accent:** it takes the place of the blue of what is chosen and of the title. In KDE these are
  two settings with the same color.
- **Label of a pressed button** keeps its color and place. In KDE it is white with a dark copy and
  moves by a pixel.
- **Focus of a drop-down** is a line of dots beside its edge. KDE fills the field with the accent.
- **Focus of check boxes and radio buttons** is inside the box. KDE draws dots around the label.
- **Focus of a list** is a line in the accent around it, because NewGUI does not draw one around the
  row.
- **Text of a drop-down** stands about a pixel below the middle. NewGUI places it like an item of a
  menu.
- **Spinners** have their buttons beside the field. In KDE they stand in its frame.
- **Sliders:** the part before the value is colored only if the program gives a color for it. KDE
  never colors it.
- **Scroll bars** have one button at each end. KDE has both at the lower or right end, and one of
  them once more at the other.
- **Trees** have no dotted lines between their rows.
- **Titles of columns** in dark windows have light text. In KDE it is nearly black there.
- **Progress bars** have the number in a label of the program's; KDE writes it beside the bar. Those
  without a known end do not move: a look gets no course of time.
- **Bars in the cells of a list** have a pale tone of the accent, since NewGUI writes text over
  them.
- **Tabs below their page** have plain corners. In KDE they are cut off in several shades.
- **Line between items of a menu** is NewGUI's.
- **Arrow of a chosen item with a submenu** is black. In KDE it turns white.
- **Radio items of a menu** have the same mark as the others: NewGUI does not tell the look which of
  the two an item is.
- **Chosen text** has a pale tone of the accent behind it, because NewGUI keeps the color of the
  text. In KDE the text turns white on the blue.
- **Tool bars** have no handle of lines at the left and no line around them.
- **Buttons at the left of a window:** KDE has two there, for the window's menu and to show the
  window on all desktops, and one with a "?" in dialogs. NewGUI does not know them; the title begins
  at the edge.
- **Switches** have no model in KDE 2: a field with the thumb of a slider.
- **Links** are blue, violet once visited, and lighter in dark colors. They were not measured.
- **Invalid text field** has a red line, `#B00020`, or `#FF8A8A` in dark colors. KDE has no color
  for it.

## Measuring again {#measuring}

`libkde2look/tools/measure/` holds what the values were measured with: a container with KDE 2.2 and
the compiler of its time, `controls.cpp`, which shows KDE's controls and windows and moves the
mouse, and the scripts that build and start it without a screen or a network. All of it comes from
the archive of Debian 3.0. KDE's libraries are under the GNU Lesser General Public License and other
free licenses, its window manager and Qt 2 under the GNU General Public License. The repository
contains nothing of them.

```sh
cd libkde2look/tools/measure
docker build -t kde2-measure .           # downloads the packages
./run.sh ~/measure > ~/measure.txt       # needs Python with Pillow
```

It takes about half a minute. The text shows the parts of the pictures the values were read
from, a character for each pixel, with the colors below; `names.txt` beside the pictures
has KDE's names of its colors and the sizes its controls ask for.
