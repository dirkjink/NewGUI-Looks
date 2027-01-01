# The look KDE 1

`libkde1look` draws NewGUI's controls and window frames after the first KDE, as it looked when
nothing was changed: gray controls whose edges are lines of light and shade, navy for what is
chosen, and windows whose title stands in a sunken box that goes over from navy to black. Its ID is
`kde1`, its display name "KDE 1". It needs only the core drawing profile (conformance level C1), so
it runs on every backend of NewGUI.

**Typical operating system:** Linux with
[KDE 1](https://en.wikipedia.org/wiki/K_Desktop_Environment_1), such as Red Hat Linux 6.2, in which
it was measured.

![NewGUI's gallery in the look KDE 1: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-kde1-light.png)

The values below were measured in Red Hat Linux 6.2 with KDE 1.1.2, from the pixels of a small
program that shows KDE's controls, menus and windows in every state: in its own colors, with a green
in place of the navy, and with dark windows. The code is written from these numbers. It contains no
code, image or font of KDE or Qt. The look is not made by those who made them, and differs from the
original [in some places](#differences).

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libkde1look_plugin`,
the file `ngui-look-kde1.so` and the look `kde1`.

## Shades {#shades}

All lines are shades of the color of windows: its brightness times or divided by a number, rounded
down. The look calculates them in the same way, so that they fit any color. They are the same as the
pixels, for light and for dark windows.

| Shade | Brightness | Light | Dark |
| --- | --- | --- | --- |
| Light | × 1.5 | `#FFFFFF` | `#5A5A5A` |
| Weaker light | × 1.15 | `#DCDCDC` | `#454545` |
| Windows | 1 | `#C0C0C0` | `#3C3C3C` |
| Shade | ÷ 2 | `#606060` | `#1E1E1E` |
| Outer line in the shade | – | `#000000` | `#000000` |

An edge has one or two lines on every side. The lines at the right and below have the corners.

| Edge | Above and at the left | Below and at the right |
| --- | --- | --- |
| Button, title of a column | light, weaker light | black, shade |
| Window, menu, button and thumb of a scroll bar | weaker light, light | black, shade |
| Tab and its page | light | black, shade |
| Pressed button | black, shade | light |
| Field, list, check box, progress bar | shade, black | light, weaker light |
| Button of a scroll bar that is held | shade, black | light |
| Open title of a menu, title of a window, hollow of a mark | shade | light |

## Controls {#controls}

| Control | What it looks like |
| --- | --- |
| Button | raised; the mouse changes nothing; pressed it is sunken, and when it stays on, it has a lighter surface too |
| Default button | a black line around the edge |
| Flat button | nothing until the mouse is over it, then the edge of a button |
| Disabled | the text in a darker gray with a light copy a pixel to the lower right |
| Focus | a line of black dots, a pixel inside the edge |
| Drop-down | a field, and in it a button as in a scroll bar, with a triangle |
| Check box | sunken, white, with a check mark; gray while it is pressed |
| Radio button | the same as a circle, with a dot |
| Slider | a sunken groove; the thumb is a button, which ends in a tip where there are marks |
| Scroll bar | every other pixel light; raised buttons and thumb; with nothing to scroll the thumb is missing and the triangles are gray |
| Progress bar | sunken and white, filled with the accent without gaps |
| Tabs | the outer corners are cut off; those not chosen are 2 lower |
| Row of a tree | a box with a plus or a minus |
| Menu | raised; the chosen item has the accent; a check mark stands in a sunken hollow, which stays gray in a chosen item |
| Group | an etched line of a dark and a light pixel |
| Handle between two views | a narrow raised bar from end to end |

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, controls, menus | `#C0C0C0` | `#3C3C3C` |
| Lists, text fields | `#FFFFFF` | `#262626` |
| Text, marks, arrows | `#000000` | `#E6E6E6` |
| Disabled text | `#A0A0A0` | `#808080` |
| Chosen rows and items, progress | `#000080`, with white text | `#3050B0`, with white text |
| Title | from `#000080` to `#000000` | from `#3050B0` to `#000000` |
| Title without the focus | `#808080` on the color of windows | `#B0B0B0` |
| Signs of the buttons of windows | `#FFFFFF` and `#707070` | the same |
| Tool tips | `#FFFFDC`, with black text | the same |

The accent of the system takes the place of the navy everywhere; the text on it is black or white,
whichever can be read.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use, rounded to
whole pixels; lines, scroll bars and window frames do not.

| Part | Size |
| --- | --- |
| Button | a line of the font, and 11 |
| Drop-down | a line of the font, and 10; its button is 16 wide |
| Text field | a line of the font, and 7 |
| Triangle | 7 × 4 |
| Check box | 13, its mark 7 × 7 |
| Radio button | 12, its dot 4 × 4 |
| Item of a menu | a line of the font, and 8; its hollow 13 wide |
| Slider | a groove of 4; the thumb 9 × 16, with a tip 9 × 18 |
| Switch | 34 × 16 |
| Progress bar | 24 high |
| Tab | 25 high, those not chosen 23 |
| Titles of columns | 21 |
| Box of a tree's row | 9 × 9 |
| Scroll bar | 16 |
| Window frame | 4 |
| Title | 18 high in an area of 24 |
| Buttons of a window | 20 × 20, 3 below the upper edge, with a gap of 2 before the last one |

## Window frame {#frame}

The frame is the one KDE's window manager kwm draws when nothing was changed: the edge of a window,
4 pixels wide. The title stands in a box with a sunken line around it, from 2 pixels beside the
frame to 2 before the buttons, whose color goes from the accent at the left to black at the right.
The title is bold and white and stands at the left. Without the focus there is no box, and the title
is gray.

At the right end stand the buttons that minimize, maximize and close: a dot, a square and a cross,
embossed in white and gray. Under the mouse they get the edge of a button. While one is held the
edge is sunken, and the sign is a pixel to the lower right. What would do nothing is left out; the
others move up.

A window that can be resized has a marked corner at the lower right: for 20 pixels in both
directions a groove takes the place of the edge. Windows without a title bar have the frame all
around. The frame resizes the window, by the corner within 20 pixels of it. There is no shadow
around the window.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; the title of the window is bold, all labels are plain. How a program or the user switches
fonts is described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **The source:** only Red Hat Linux 6.2 was measured, with KDE 1.1.2, Qt 1.45 and the font
  Helvetica. KDE 1 could draw its controls like Motif too, and its windows with pictures; only what
  it starts with is drawn.
- **Dark variant:** KDE 1 has none of its own, but it draws in any color. The dark colors here are
  chosen; the shades of them follow KDE. The navy is a lighter blue in them, since it hardly stands
  out from a dark window.
- **Marks and arrows of dark windows** are light. KDE's check mark is black on dark gray.
- **Disabled text of dark windows** is lighter than the window. In KDE it is darker.
- **Accent:** it takes the place of the navy of what is chosen and of the title. In KDE these are
  two settings with the same color.
- **Scroll bars and buttons that are on:** KDE draws every other pixel in the light color. The look
  draws the mean of the two. In dark windows KDE takes white for the buttons, on which their text
  cannot be read; the look takes the light shade.
- **Label of a pressed button** keeps its place. In KDE it moves by a pixel.
- **Focus of a drop-down** is a line of dots in its field. KDE fills the field with the accent too.
- **Focus of check boxes and radio buttons** is inside the box. KDE draws dots around the label.
- **Focus of a slider** is on its thumb. KDE draws dots around the whole slider.
- **Focus of a list:** KDE draws yellow dots around the chosen row. NewGUI does not tell the look
  which row has the focus.
- **Spinners** have their buttons beside each other, with a plus and a minus. They are those of
  KDE's own spinner, where they stand above each other. The one from Qt has triangles.
- **Sliders:** the part before the value is colored only if the program gives a color for it. KDE
  never colors it. The thumb has its tip only if the program asks for that kind of thumb.
- **Trees** have no dotted lines between their rows.
- **Progress bars** have the number in a label of the program's; KDE writes it in the bar. Qt's own
  progress bar has blocks with gaps; the look draws KDE's.
- **Bars in the cells of a list** have a pale tone of the accent, since NewGUI writes text over
  them.
- **Line between items of a menu** is NewGUI's.
- **Radio items of a menu** have the same mark as the others: NewGUI does not tell the look which of
  the two an item is.
- **Chosen text** has a pale tone of the accent behind it, because NewGUI keeps the color of the
  text. In KDE the text turns white on the navy.
- **Tool bars** have no handle of slanted lines at the left, nor has the menu bar.
- **Buttons at the left of a window:** KDE has two there, for the window's menu and to show the
  window on all desktops. NewGUI does not know them; the title begins at the edge.
- **Switches** have no model in KDE 1: a field with a button in it, in the accent when on.
- **Links** are blue, violet once visited, and lighter in dark colors. They were not measured.
- **Invalid text field** has a red line, `#B00020`, or `#FF8A8A` in dark colors. KDE has no color
  for it.

## Measuring again {#measuring}

`libkde1look/tools/measure/` holds what the values were measured with: a container with KDE 1.1.2
and the compiler of its time, `controls.cpp`, which shows KDE's controls and windows and moves the
mouse, and the scripts that build and start it without a screen or a network. All of it comes from
Red Hat's archive of Red Hat Linux 6.2; `SHA256` has the checksum of each package. KDE's libraries
are under the GNU Library General Public License and other free licenses, its window manager under
the GNU General Public License, Qt 1.45 under the Qt Free Edition License, which allows to use it
and to develop free software with it. The repository contains nothing of them.

```sh
cd libkde1look/tools/measure
docker build -t kde1-measure .           # downloads the packages
./run.sh ~/measure > ~/measure.txt       # needs Python with Pillow
```

It takes about half a minute. The text shows the parts of the pictures the values were read
from, a character for each pixel, with the colors below; `names.txt` beside the pictures
has KDE's names of its colors and the sizes its controls ask for.
