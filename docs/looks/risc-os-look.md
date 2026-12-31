# The look RISC OS

`libriscoslook` draws NewGUI's controls and window frames after RISC OS 5, the
system of Acorn's computers: light gray windows with edges two pixels wide, a cream
ring around the default button, a green ball in the chosen radio button, sliders
without a thumb, menus in black and white, and a window frame whose title bar turns
cream with the focus. Its ID is `risc-os`, its display name "RISC OS". It needs only
the core drawing profile (conformance level C1), so it runs on every backend of
NewGUI.

**Typical operating system:** RISC OS, on Acorn's Archimedes and Risc PC, today on
the Raspberry Pi and other computers with an ARM processor.

![NewGUI's gallery in the look RISC OS: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-risc-os-light.png)

The values below were measured in RISC OS 5.30 as it is delivered, from the pixels
of a small program that shows the controls of its Window Manager, and from its
settings of the mouse. The code is written from these numbers. It contains no code,
image, texture or font of RISC OS: the signs are drawn from lines. The name says what
the look was measured from. The look is not made by those who make RISC OS, and
differs from it [in many places](#differences).

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libriscoslook_plugin`,
the file `ngui-look-risc-os.so` and the look `risc-os`.

## Surfaces {#surfaces}

An edge is two pixels wide, of which one color lies above and at the left and
another one below and at the right.

| Edge | Color | Surface | Used for |
| --- | --- | --- | --- |
| Raised | light, dark | the window's | buttons, check boxes, tabs |
| Pressed | dark, light | darker | the same while pressed; check boxes and radio buttons that are on have a lighter one |
| Sunken | dark, light | the window's | sliders, progress bars, the value of a drop-down |
| Etched | gray and light inside it, on all sides | the window's | groups, pages of tabs |
| Slab | light, half of it; darker, dark | its own | title bars, buttons in a window's frame, scroll bars, titles of columns |

The Window Manager has fixed grays. The rules of the look give the measured ones for
the gray of its windows:

| Shade | From the surface's color |
| --- | --- |
| Light | 140 % of its mean of the way to white, at least 25 % and at most all |
| Dark | 54 % of it |
| Pressed | 69.2 % of it |
| On | 92.3 % of it |
| Line of a group | 84.6 % of it |
| Disabled controls | the middle between each color and the light one |
| Disabled text and signs | 42 % of the way to black, on a dark surface to white |
| Slab | surface 16 % and second line 50 % of the way to its light; dark lines 82 % and 63.6 % of it, 90 % while pressed |

The mean is that of red, green and blue. On a dark surface the pressed shades are at
least 6 % of white darker than it.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, controls | `#DDDDDD` | `#3A3A3A` |
| Lists, menus, text fields, rest of a slider | `#FFFFFF` | `#262626` |
| Light and dark edge | `#FFFFFF`, `#777777` | by the rules above |
| Pressed, on | `#999999`, `#CCCCCC` | by the rules above |
| Text, signs, the line of a text field, the focus | `#000000` | `#E6E6E6` |
| Selected rows and items of menus | `#000000` with `#FFFFFF` | `#E6E6E6` with `#262626` |
| Ring of the default button | `#EEEEBB` | `#56562E` |
| Ball of a radio button | `#77DD77` with `#44AA44` | the same |
| Filled part of sliders, progress bars and switches | `#777777` | `#A0A0A0` |
| Title bar without and with the focus | `#BBBBBB`, `#EEEEBB` | `#4A4A4A`, `#56562E` |
| Lines around a window and its parts | `#000000` | the same |

The accent of the system takes the place of the filled part alone; without one it
stays gray. The dark colors are the look's own.

## Sizes {#sizes}

In pixels at 12 pt (15 pixels), with 90 pixels to the inch. Sizes of controls follow
the font in use, rounded to whole pixels; lines, scroll bars and window frames do not.

| Part | Size |
| --- | --- |
| Button, text field | 26 high |
| Ring of the default button | 3 wide |
| Drop-down | the value 26 high, 3 free, then a button of 22 |
| Check box, radio button | a box of 22; a round one of 18 with a ball of 10 |
| Slider, progress bar | 20 high: an edge of 2, 4 free, a bar of 8 |
| Marks of a slider | 4 |
| Switch | 40 × 20 |
| Frame of a group | 4: two lines of 2 |
| Menu | items 22 high; the black bar begins 13 from both edges, the check mark and the triangle of a submenu lie beside it |
| Titles of columns | at least 20 high |
| Scroll bar | 21 with its black lines; the thumb lies between two grooves |
| Focus | a line of 1 |
| Window frame | a black line of 1; what one drags to resize lies 4 outside it |
| Title bar | 20 with the black line below; its buttons are as wide |
| Button that resizes a document's window | 21, where the scroll bars meet |

The mouse alone changes nothing but flat buttons. Nothing has a shadow.

## Window frame {#frame}

At the left of the title bar is the button that closes, at the right end the one that
minimizes, with a circle, and the one that maximizes, with a triangle in its corner.
What would do nothing is left out; floating windows have the button that closes
alone. The title is plain and in the middle. With the focus the whole frame is cream,
without it gray. A window for documents has the button that resizes in its lower
right corner, over the content, if it is larger than 42 × 42.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings. The font of RISC OS, Homerton, is not used. How a program or the user
switches fonts is described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **Surfaces** are plain. RISC OS lays a texture like paper over its windows and a
  grain over their frames; the look has the mean color of each.
- **Title bars** have no button at the left that puts the window behind the others:
  NewGUI has none. The button that minimizes is there in RISC OS only if the user
  chose so in the settings.
- **The button that maximizes** keeps its sign. In RISC OS the triangle stands in
  the opposite corner once the window is large.
- **Resizing:** a window can be resized at every edge, by a strip outside its line.
  RISC OS has only the button in the corner, which the look gives to windows for
  documents.
- **Scroll bars** stay gray. In RISC OS their buttons turn cream with the title bar,
  but the look is not told there whether the window has the focus.
- **Focus** of a control is a black line inside it. RISC OS shows it by the text
  cursor alone, which is red there; NewGUI draws the cursor.
- **Text fields** have a black line, as in the settings of RISC OS. Those of the
  Window Manager can have a sunken edge around it as well.
- **Selected text** lies on a light gray. In RISC OS it is white on black, but NewGUI
  keeps the text's color.
- **Default button:** the ring is 3 wide, not 6, and keeps within the control.
- **Drop-downs:** their text lies a pixel or two below the middle, where NewGUI puts
  an item of a menu.
- **Spinner** has NewGUI's signs, not two triangles beside the field.
- **Menus** have no title bar, which NewGUI does not know. The line between items is
  dashed as in RISC OS. In a **menu bar**, which RISC OS does not have, the open title
  is black like a selected item.
- **Radio items of a menu** have a check mark like the others: NewGUI does not tell
  the look which of the two an item is.
- **Dark variant:** the colors are the look's own.
- **Tabs, switches, check boxes between on and off, flat buttons, trees, titles of
  columns, split views** have no model in the parts that were measured: raised
  buttons of which one is pressed, a slider with a small button in it, a bar in the
  box, an edge only under the mouse, the triangle of a menu that points to the rows,
  parts of a window's frame, and an etched line.
- **Invalid text field** has a red line, `#C00000`; **links** are blue, and purple
  once visited; **tool tips** have the window's color. None of them has a model.

## Measuring again {#measuring}

`libriscoslook/tools/measure/` holds what the values were measured with: a container
with the emulator RPCEmu, a program in BBC BASIC that shows the controls, and the
scripts that run it without a screen or a network. The emulator is built from its
author's source; RISC OS 5.30 and its disc come from RISC OS Open, which gives them
out under the Apache License 2.0. All three are checked against their sums; the
repository contains none of them.

```sh
cd libriscoslook/tools/measure
docker build -t risc-os-measure .      # about two minutes
./run.sh ~/measure > ~/measure.txt     # needs Python with Pillow
```

It takes less than half a minute. The text shows the parts of the pictures the values
were read from, as the colors of their pixels.
