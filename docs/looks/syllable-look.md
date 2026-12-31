# The look Syllable

`libsyllablelook` draws NewGUI's controls and window frames after Syllable
Desktop, a free operating system descended from AtheOS: light gray controls with
white and dark edges, a green line around what has the focus, and a blue window
frame with three wide buttons. Its ID is `syllable`, its display name
"Syllable". It needs only the core drawing profile (conformance level C1), so it
runs on every backend of NewGUI.

**Typical operating system:** Syllable Desktop, the successor of AtheOS. It was
measured in its release 0.6.7 of April 2012.

![NewGUI's gallery in the look Syllable: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-syllable-light.png)

The values below were measured in Syllable itself, running in an emulated
computer, from the pixels of a small program that shows its controls, menus and
windows in every state. The code is written from these numbers. It contains no
code, image or font of Syllable. The look is not made by those who made
Syllable, and differs from the original [in some places](#differences).

The frame of windows is called "Blue"; it is by John Aspras and Arno Klenke, and
the one Syllable starts with.

How to see the look in NewGUI's gallery, and why icons of buttons can be missing
with a plugin, is the same as for [the Yaru look](yaru-look.md#gallery); the
target is `libsyllablelook_plugin`, the file `ngui-look-syllable.so` and the
look `syllable`.

## Surfaces {#surfaces}

Every edge is made of two lines, an outer and an inner one:

| Part | Raised | Sunken |
| --- | --- | --- |
| Outer line | `#8A8A8A` | `#969696` |
| Inner line, above and at the left | `#FFFFFF` | `#8A8A8A` |
| Inner line, below and at the right | `#969696` | `#CBCBCB` |

Pages of tabs and tabs have an outer line of `#797979` above and at the left and
of `#484848` below and at the right. Surfaces have one color, without a
gradient.

## Controls {#controls}

| State | A button |
| --- | --- |
| At rest and under the mouse | raised, `#D3D3D3`, with a black label |
| Pressed or on | sunken; the label moves a pixel to the right and down |
| Disabled | raised; the label is gray, a pixel up and to the left of a white copy |
| With the focus | a green line around it; the button is smaller by that |
| Default button | a black line instead of the green one |

Nothing changes under the mouse, whatever the control. Flat buttons, as in tool
bars, show an edge only while the mouse is over them.

A check box is a raised square with a cross. A radio button is a small sunken
disk, white with a black dot, and looks the same when it is disabled. Neither
changes while it is pressed.

Text fields and lists are white and sunken. A drop-down is a text field with a
raised button beside it, which is sunken while the list is open. The two buttons
beside a number stand above each other, each with an arrow.

The lane of a slider is a narrow sunken groove, its handle a raised plate; the
marks below it have a dark and a light line each. A progress bar has a black
line around it and is filled with a pale blue, right up to that line.

Scroll bars have a dark lane between two lines at their sides. Their buttons
have a single line around them, which is reversed while they are pressed, and
the handle has three notches. With nothing to scroll the handle takes all the
room; the arrows stay black.

The upper left corner of a tab is cut off. The chosen one stands 2 pixels above
the others. A groove surrounds a group of controls. A splitter has a dark line
at one side and a light one at the other.

## Menus and lists {#menus}

Menus and menu bars have a single line, light above and at the left and dark
below and at the right. The chosen item and an open title of a menu bar are blue
with black text. A tick stands before an item that is on. There is no shadow.

A chosen row of a list is pale blue with black text, and its left corners are
round. Titles of columns are raised and do not change while they are pressed. A
box with round corners and a minus or a plus closes and opens a row.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, buttons, tabs | `#D3D3D3` | `#3A3A3A` |
| Menus | `#D7D7D7` | `#404040` |
| Titles of columns | `#D3D3D7` | `#3C3C40` |
| Text, signs | `#000000` | `#E6E6E6` |
| Disabled text | `#646464` | `#8C8C8C` |
| Disabled arrows | `#707070` | `#808080` |
| Lists | `#FFFFFF` | `#262626` |
| Text fields | `#F8FCF8` | `#262826` |
| Disabled text fields | `#D0D0D0` | `#343434` |
| Lanes | `#787878` | `#202020` |
| Edges: light, soft, dark, outer | `#FFFFFF`, `#CBCBCB`, `#969696`, `#8A8A8A` | `#606060`, `#4A4A4A`, `#202020`, `#181818` |
| Chosen items of menus | `#6586F7` | the same |
| Chosen rows, progress bars | `#BAC7E3` | the same |
| Focus | `#00CC00` | the same |
| Tool tips | `#FFF1BE` with black text | the same |
| Window frame | see [below](#frame) | the same with the focus, a darker gray without it |

The light colors are measured, those of tool tips and the dark ones are chosen:
Syllable has no dark colors of its own.

The accent of the system takes the place of the blue in menus and in the window
frame; rows and progress bars have a paler tone of it. The text on it is white
or black, whichever can be read better. The green of the focus stays.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use,
rounded to whole pixels; lines, scroll bars and window frames do not.

| Part | Size |
| --- | --- |
| Button | a line of the font, and 10 |
| Drop-down | a line of the font, and 9; its button 21 wide |
| Text field | a line of the font, and 8 |
| Check box, radio button | 14, 12 |
| Slider | the lane 7 high, the handle 11 × 15 |
| Switch | 36 × 16 |
| Progress bar | a black line and what is done right beside it |
| Tab | a line of the font, and 12 with the lines of the page |
| Titles of columns | 20 |
| Scroll bar | 16 |
| Notches | 6 long, one every 5 pixels |
| Title bar | 25 with the lines around it |
| Window frame | 5 at the sides and below |
| Buttons of a window | 24 × 18 |

The size of switches is chosen, all others follow the measured ones.

## Window frame {#frame}

| Part | With the focus | Without it |
| --- | --- | --- |
| Outer line | `#0F2032` | the same |
| Second line, above and at the left | `#6490DF` | `#F4F4F4` |
| Second line, below and at the right | `#193E50` | `#B8B8B8` |
| Title bar, downwards | `#224990` to `#4C73BA` | `#C1C1C1` to `#EBEBEB` |
| Sides | `#3E65AC` | `#BFBFBF` |
| Line around the content | `#1D4062` | the same |
| Title | white | `#808080` |

In the original the frame has these colors whatever those of the system are. The
buttons are plates with cut corners that get darker downwards, blue or gray,
with a bar, a window or a cross in white. One that is pressed gets lighter
downwards instead, and is blue also in a window without the focus. The one that
closes stands at the end of the title bar, those that maximize and minimize 27
and 52 pixels before it; where one is missing, its place stays empty.

The frame resizes the window: 4 pixels deep above, over its whole width at the
sides and below. The corners do so in both directions, 16 pixels along the edges
above and below and 8 pixels up the sides. The rest of the title bar moves the
window. Windows without a title bar have the frame all around. There is no
shadow around the window.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; labels and titles are plain. How a program or the user switches fonts
is described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **The version:** only Syllable Desktop 0.6.7 was measured, with its own colors
  and fonts and the window frame it starts with. Other releases and frames look
  different.
- **Dark variant:** Syllable has none. The dark colors are chosen.
- **Accent:** Syllable has a fixed color for each part, and its frame is always
  blue. Here chosen items of menus, chosen rows, progress bars and the frame
  follow the system's accent. The focus stays green.
- **The button at the left**, which opens the menu of the window, is missing.
  NewGUI has no such button. The title stands further to the left instead.
- **The fonts** are those of the desktop: Syllable has DejaVu Sans, and a
  condensed one in titles.
- **A title that is too long** ends in an ellipsis.
- **Scroll bars** have both buttons at both ends in the original. In NewGUI that
  is a setting of the program or the user, not of the look, and by default there
  is one at each end. The buttons are square instead of 12 pixels long.
- **Focus:** text fields and drop-downs of the original show only the caret,
  lists, tabs and radio buttons nothing. Here a green line shows it on
  drop-downs, lists, tabs, radio buttons and switches.
- **Flat buttons** have an edge under the mouse, so that one finds them.
- **Handles of sliders** are always square plates. Syllable also has triangles
  and diamonds, which a program chooses; NewGUI does not tell the look of them.
- **The white copy below disabled text** is missing in dark windows and beside
  an icon.
- **Chosen text** has a pale tone of the accent behind it, because NewGUI keeps
  the color of the text.
- **Radio items of a menu** have the tick of the others: NewGUI does not tell
  the look what an item is.
- **The line around a menu** is drawn by NewGUI, a pixel around the look's own
  edge.
- **Sliders:** the part before the value is colored only if the program gives a
  color for it. Syllable never colors it.
- **A color the program gives** tints a progress bar.
- **Bars in the cells of a list** have a pale tone of the accent, since NewGUI
  writes text over them.
- **Status bars** have no sunken panels: NewGUI has no such control.
- **Switches, marks that are neither on nor off and arrows that show the order
  of a list** have no model in Syllable. A switch is a lane, blue where it is
  on, with a handle; the mark is a bar.
- **Links** are blue, violet once visited, and lighter in dark colors. They were
  not measured.
- **Invalid text field** has a red line, `#B00020`, or `#FF8A8A` in dark colors.
  Syllable has no color for it.

## Measuring again {#measuring}

`libsyllablelook/tools/measure/` holds what the values were measured with: a
container with QEMU, which builds `controls.cpp`, a program that shows
Syllable's controls and windows, and CDs of Syllable that start it;
`measure.py`, which starts them, moves the mouse, drags the edges and takes the
pictures; and the scripts for all of it, without a screen or a network. The CD
and the headers come from the project's page at SourceForge; the container
checks their checksums. Syllable is under the GNU General Public License, its
library under the GNU Lesser General Public License. The repository contains
nothing of them.

```sh
cd libsyllablelook/tools/measure
docker build -t syllable-measure .  # downloads the CD
./run.sh ~/measure > ~/measure.txt  # needs /dev/kvm, and Python with Pillow
```

The text shows what a drag at each part of the frame moved and how far its
corners reach, then the parts of the pictures the values were read from, a
character for each pixel, with the colors below, and the colors along the
surfaces. For the lines named "own colors", each color of Syllable's settings
had a value of its own, which shows where it is used. `sizes.png` has the sizes
the controls ask for. The pixels in the look's tests are from these pictures.
