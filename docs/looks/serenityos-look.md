# The look SerenityOS

`libserenityoslook` draws NewGUI's controls and window frames after the operating system
SerenityOS: gray controls with edges of light and shade as in the nineties, a reddish brown title
bar that turns to a light orange behind fine stripes, white menus with a gray stripe for their
marks, and soft shadows. Its ID is `serenityos`, its display name "SerenityOS". It needs only the
core drawing profile (conformance level C1), so it runs on every backend of NewGUI.

**Typical operating system:** [SerenityOS](https://serenityos.org).

![NewGUI's gallery in the look SerenityOS: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-serenityos-light.png)

The values below were measured in SerenityOS itself, from the pixels of a small program that
shows its controls, menus and window in every state, once in the color scheme "Default" and once
in "Dark". The code is written from these numbers. It contains no code, image or font of
SerenityOS. The name says what the look was measured from. The look is not made by those who
make SerenityOS, and differs from it [in many places](#differences).

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libserenityoslook_plugin`,
the file `ngui-look-serenityos.so` and the look `serenityos`.

## Edges {#edges}

Every control is made of lines a pixel wide. Each scheme has its own colors for them, whatever
surface they are drawn on:

| Line | Light | Dark |
| --- | --- | --- |
| Light | `#FFFFFF` | `#6F6F6F` |
| Shade | `#808080` | `#3D3E40` |
| Dark | `#404040` | `#2E2F30` |

| Edge | Above and at the left | Below and at the right |
| --- | --- | --- |
| Buttons, thumbs of sliders | light | shade, dark outside |
| Windows, scroll bars, the buttons of drop-downs and spinners | light inside a line of the surface | shade, dark outside |
| Pressed or on | dark outside, shade | a line of the surface, light outside |
| Fields, lists, check boxes, progress bars | shade outside, dark | a line of the window, light outside |
| Flat buttons under the mouse | light | shade |
| Open title of a menu bar, flat buttons pressed | shade | light |

## Controls {#controls}

| State | A button |
| --- | --- |
| At rest | its edge |
| Under the mouse | a lighter surface |
| Pressed | the edge the other way round, the lighter surface |
| On | the edge the other way round; every other pixel of the surface white, here the mean of both |
| With the focus | a dark line around it, and gray dots 4 inside its sides |
| Default button | the dark line alone |
| Disabled | gray text with a white copy below it |

Flat buttons, as in tool bars, show nothing of this until the mouse is over them. A drop-down is
a field with a button in it. Text fields show the focus only by their cursor. Disabled fields
have the color of the window.

A slider has a groove of two lines and a small button as its thumb, which is sunken when
disabled. Scroll bars have a button at each end and no thumb when there is nothing to scroll. The
colors of a progress bar belong to the whole bar; the progress uncovers them. The handle between
two views has twelve small squares.

The chosen tab is open to its page and marked by three lines in the accent, a dark one and two
that get lighter to the right. The others stand 2 lower. The titles of columns are buttons with
bold text.

A menu is white with a black line around it. The stripe at its left has the color of windows;
marks stand in it, in the box of a check box. The chosen item has a light tone of the accent
with a darker line around it.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows | `#D4D0C8` | `#323232` |
| Buttons, thumbs, tabs and their pages, titles of columns, window frames | `#D4D0C8` | `#555555` |
| The same under the mouse | `#E3DFDB` | `#696969` |
| Behind the thumb of a scroll bar | `#EAE8E4` | `#626262` |
| Lists, text fields, check boxes | `#FFFFFF` | `#424242` |
| Menus | `#FFFFFF` | `#444444` |
| Chosen item of a menu, its line | `#D2C0B6`, `#69605B` | `#666666`, `#333333` |
| Text | `#000000` | `#FFFFFF` |
| Disabled text, its copy | `#808080`, `#FFFFFF` | `#A0A0A0`, `#14141A` |
| Dots of the focus | `#909090` | `#606060` |
| Chosen rows, with white text | `#84351A` | `#14141A` |
| The same without the focus | `#606060` | the same |
| Title bar | `#6E2209` to `#F4CA9E` | `#3D3D4F` to `#B7B7DA` |
| Title bar without the focus | `#808080` to `#C0C0C0` | `#606060` to `#A0A0A0` |
| Lines of the chosen tab | `#553725`; `#AB6E4A` to `#FFA56F` | `#26262F`; `#4D4D5F` to `#73738E` |
| Links, pressed, visited | `#0000FF`, `#FF0000`, `#FF00FF` | `#8888CC`, `#CC8888`, `#CC88CC` |
| Tool tips | `#FFFFE1`, with black text | `#444444`, with white text |

SerenityOS has a color for each of these parts and no single accent. If the system names one, it
takes the place of the browns and grayish blues: the title bar begins with it and ends with a
tone 60 % on the way to white, chosen rows and the lines of a tab have it, and in light colors
the chosen item of a menu has a third of it on white. The text on it is black or white,
whichever can be read.

## Sizes {#sizes}

In pixels with a font of 11 pixels, whose capitals are as high as those of SerenityOS's font.
Sizes of controls follow the font in use, rounded to whole pixels; lines, scroll bars and window
frames do not.

| Part | Size |
| --- | --- |
| Button, drop-down, text field, progress bar | 22 |
| Button of a drop-down | 15 wide, its arrow 6 × 3 |
| Check box | 13, its mark 7 |
| Radio button | 12, its dot 4 |
| Slider | a groove of 2; the thumb 8 × 20 |
| Switch | 34 × 16 |
| Item of a menu | 22; the stripe 24 wide |
| Titles of columns | 16 |
| Box of a tree's row | 9 |
| Tabs | 22 |
| Scroll bar | 16; the arrows 7 × 4 |
| Window frame | 4 |
| Title bar | 19, and a line below it; 15 for floating windows |
| Buttons of a window | 15 × 15, 2 from the upper and the right edge |
| Shadow of windows and menus | 12 |

## Window frame {#frame}

The frame has the edge of scroll bars and lies all around the window and its title bar. The title
is white and bold, with a dark copy a pixel below and to the right of it. From 4 pixels after it
to 2 before the buttons, every other row is a stripe in the color the title bar begins with, or
black in dark colors. Floating windows have a lower title bar without stripes.

At the right end the buttons that minimize, maximize and close touch each other: a triangle down,
one up and a cross. They get lighter under the mouse, and pressed their sign moves by a pixel.
What would do nothing is left out, and the others move up. Windows without a title bar have
the frame all around.

The frame resizes the window, by the corner within 24 pixels of it. In light colors a black
shadow lies evenly around windows and menus, 46 % opaque at their edge. In dark colors there is
none, as in the scheme "Dark".

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; the titles of columns and windows are bold. How a program or the user switches fonts is
described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **The source:** SerenityOS has no releases. A state of December 27, 2026 was measured, with two
  of its many color schemes. Others may have other signs, frames or round corners.
- **Accent:** SerenityOS has none. The look derives its colors from that of the system, if there is
  one; see [the colors](#colors).
- **Font:** SerenityOS draws its own font "Katica" as pixels. The look takes that of the desktop.
- **Buttons that are on** have the mean of two colors as their surface, and plain text. In
  SerenityOS every other pixel is white, and the text is bold. The groove of a scroll bar has
  the mean too.
- **Focus of check boxes and radio buttons** is a line of dots around the box. SerenityOS draws it
  around the label.
- **Focus of a slider** is a line of dots in its thumb. SerenityOS does not show it.
- **Disabled radio buttons** have the window's color and a gray dot. In SerenityOS only the label
  is gray.
- **Spinners** have their buttons beside the field. In SerenityOS they are inside its edge.
- **Text of a drop-down** stands about a pixel below the middle. NewGUI places it like an item of
  a menu.
- **Lists:** SerenityOS gives every second row a gray surface. NewGUI does not tell the look which
  row it draws.
- **Trees** have no lines between their boxes, and a chosen row is colored from side to side. In
  SerenityOS lines lead to each row, and only the text has the color.
- **Line between items of a menu** is NewGUI's.
- **Marks in menus:** radio items have a check box like the others, and an item without a mark has
  no empty box: NewGUI does not tell the look what kind of item it is.
- **Chosen text** has a pale tone of the accent behind it, because NewGUI keeps the color of the
  text. In SerenityOS the text turns white.
- **Sliders:** the part before the value is colored only if the program gives a color for it.
  SerenityOS never colors it.
- **Status bars** have no sunken fields, and no grip in the corner by which one resizes the window.
  Here the frame alone does.
- **Window's icon:** SerenityOS shows it at the left of the title and opens the window's menu
  there. NewGUI knows no button for it; the title begins at the left edge.
- **Buttons of floating windows** stand at the upper edge of the lower title bar. This follows the
  sizes SerenityOS computes; such a window was not measured.
- **Room for the shadow:** in dark colors windows and menus are as much larger as in light ones,
  without a shadow: the look is asked before it knows the colors.
- **Switches** have no model in SerenityOS: a slider with two places.
- **Invalid text field** has a red line, `#C00000`, or `#FF8A8A` in dark colors. SerenityOS has no
  color for it.

## Measuring again {#measuring}

`libserenityoslook/tools/measure/` holds what the values were measured with: `Dockerfile` with
`build.sh` and `images.sh`, which build SerenityOS from a fixed commit, `controls.cpp`, which shows
its controls, `vm.py`, which starts it in QEMU, moves the mouse and takes the pictures, and the
script that starts both color schemes at once, without a screen or a network. SerenityOS is under
the two-clause BSD license. The repository contains nothing of it.

```sh
cd libserenityoslook/tools/measure
docker build -t serenityos-measure .     # 20 minutes with 20 cores
./run.sh ~/measure > ~/measure.txt       # needs KVM, and Python with Pillow
```

The build also makes the compiler of SerenityOS, whose sources its own scripts load and check.
The measurement takes about half a minute. The text shows the parts of the pictures the values
were read from, a character for each pixel, with the colors below.
