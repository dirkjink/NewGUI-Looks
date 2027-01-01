# The look OPEN LOOK

`libopenlooklook` draws NewGUI's controls and window frames after OPEN LOOK, the
interface of Sun's OpenWindows, as its toolkit XView and its window manager olwm
drew it: one gray surface with thin edges of light and shade, buttons with round
ends, carved triangles where a menu opens, black gauges, a scroll bar on a cable,
raised corners on the window and a pushpin in its title bar. Its ID is
`open-look`, its display name "OPEN LOOK". It needs only the core drawing profile
(conformance level C1), so it runs on every backend of NewGUI.

**Typical operating system:** SunOS and the first versions of Solaris, with
OpenWindows, about 1989 to 1995; later Linux, with XView and olwm.

![NewGUI's gallery in the look OPEN LOOK: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-open-look-light.png)

The values below were measured with XView 3.2 and olwm as Debian had them, from
the pixels of a small program that shows its controls. The code is written from
these numbers. It contains no code, image or font of theirs: the signs, which
OPEN LOOK has in a font of its own, are drawn from lines. "OPEN LOOK" is a
trademark of its owner; the name says what the look was measured from. The look
is neither certified nor made by those who specified OPEN LOOK, and differs from
it [in many places](#differences).

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libopenlooklook_plugin`,
the file `ngui-look-open-look.so` and the look `open-look`.

## Surfaces {#surfaces}

An edge is one line, of which one color lies above and at the left and another
one below and at the right.

| Edge | Line | Surface | Used for |
| --- | --- | --- | --- |
| Raised | light, dark | the window's | buttons, check boxes, tabs, thumbs, spinners, menus, marks of a slider, corners of a window |
| Pressed | dark, light | darker | the same while pressed, and what is on or chosen: tabs, rows, items of menus |
| Groove | dark, light | darker | sliders, progress bars, switches, carved triangles |
| Etched | dark, light, and light, dark inside it | the window's | lists, groups, pages of tabs |

Buttons, sliders, progress bars and the item of a menu under the mouse have
round ends. Boxes without them lack the pixel in each corner.

OPEN LOOK derives the shades from the color of the window, which the user
chooses. The rules of the look give the measured ones for its gray:

| Shade | From the surface's color |
| --- | --- |
| Light | 98 % of its mean of the way to white, at least 25 % and at most all |
| Dark | 50 % of it |
| Pressed, grooves | 89.7 % of it, a little darker on a dark surface |
| Disabled controls | the middle between each color and the surface |
| Disabled text and signs | half of the way to black, on a dark surface to white |
| Inside of a triangle, arrows of scroll bars | as grooves, and as the dark shade; on a dark surface half of the way to white |

The mean is that of red, green and blue.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, controls, menus, lists, text fields | `#CCCCCC` | `#3A3A3A` |
| Light and dark edge | `#F4F4F4`, `#666666` | by the rules above |
| Pressed and grooves | `#B7B7B7` | by the rules above |
| Selected rows and items of menus | `#B7B7B7` | `#555555` |
| Text, signs, the focus | `#000000` | `#E6E6E6` |
| Filled part of gauges, sliders and switches | `#000000` | `#C8C8C8` |
| Line around a window | `#000000` | the same |

The accent of the system takes the place of the filled part alone; without one it
stays black. The dark colors are the look's own.

## Sizes {#sizes}

In pixels at 9 pt (12 pixels). Sizes of controls follow the font in use, rounded
to whole pixels; lines, scroll bars and window frames do not.

| Part | Size |
| --- | --- |
| Button | 22 high; the second line of the default button lies 2 inside the first |
| Drop-down, text field | 22 high, more when the font's line needs it; two lines below the field |
| Triangle | 7 × 7 |
| Check box, radio button | 13, in a square of 17, which the check mark reaches into |
| Slider | groove of 5, thumb 10 × 14, marks of 6 |
| Progress bar | 11 high, its color 5 high with a line of shine in the second row |
| Switch | 32 × 15 |
| Bar of a tab view | 28: the tabs, 3 free and the edge of the page |
| Menu | items 22 high, the shape of the one under the mouse 2 from the next; label 18 from the edge |
| Titles of columns | at least 20 high |
| Sign of a tree | 14 |
| Scroll bar | 14, its cable 3, its arrows 8 × 4 |
| Focus | a triangle 9 wide and 5 high |
| Window frame | 5, its black line 3 wide with the focus and 2 without; the corners are 11 long |
| Title bar | 22 with a carved line below; its buttons 16 |
| Title bar of a floating window | 18, with the pushpin alone |

The mouse alone changes nothing but flat buttons. Nothing has a shadow.

## Window frame {#frame}

At the left of the title bar is the button with the triangle, which minimizes,
and beside it the pushpin, which closes and is pulled out while pressed; at the
right end is the button that maximizes. What would do nothing is left out. The
title is bold and in the middle; with the focus it stands between two carved
lines. The frame resizes the window, its corners reach 22 along the edges; a
window that cannot be resized has none of the raised corners.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; titles of windows and columns are bold. OPEN LOOK was measured with a
sans-serif font of the X server at 12 pixels; its own, Lucida, is not used. How a
program or the user switches fonts is described for
[the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **Title bars:** the button with the triangle minimizes, and the pushpin closes.
  In OPEN LOOK a click on the first does the same, but the right mouse button
  opens the window's menu on it, which has the item to quit; only pop-up windows
  have a pushpin, and it closes them when it is pulled out. NewGUI has no button
  for the menu, and a window that cannot be closed in its frame would surprise.
  The button that maximizes has no model.
- **Dark variant:** the colors are the look's own. In it, triangles and the arrows
  of scroll bars are light, since a dark sign carved into a dark surface cannot be
  seen.
- **Drop-downs** are buttons with a menu that show their value. In OPEN LOOK the
  value stands beside a small button with the triangle. Their text lies a pixel
  or two below the middle, where NewGUI puts an item of a menu.
- **Radio buttons** are round buttons that stay pressed, with a dot. OPEN LOOK
  lets one choose among boxes that stand edge to edge, as the **tabs** of the look
  do; it has no tabs.
- **What is disabled** is drawn with every other pixel in OPEN LOOK, as is the
  cable of a scroll bar. The look draws the mean of the two colors.
- **Focus** is a triangle inside the lower edge of the control, half as high as in
  OPEN LOOK, where it stands half below the control: a view cannot draw there.
- **Focus of a text field** makes its lines black. In OPEN LOOK the text cursor
  becomes a triangle, but NewGUI draws the cursor.
- **Focus of a list** is not marked; in OPEN LOOK the triangle points to the row.
- **Text fields** have no small buttons at their ends when the text is too long
  for them, and those of many lines look like a list, not framed in black.
- **Selected text** lies on a light gray. In OPEN LOOK it exchanges its color with
  the window's, but NewGUI keeps the text's color.
- **Spinner** has NewGUI's signs, not two triangles.
- **Scroll bars** have a button at each end. In OPEN LOOK the two arrows are parts
  of the box that moves along the cable, the "elevator"; the cable is black as far
  as the page shows, and has a small box at each end that leads there.
- **Sliders** have no boxes at their ends, which OPEN LOOK can show.
- **Menus** have no pushpin that keeps them open, and do not mark their default
  item with a ring: NewGUI has neither. The titles of a **menu bar** look like
  buttons only while their menu is open; OPEN LOOK has buttons in a row instead.
- **Radio items of a menu** have a check mark like the others: NewGUI does not tell
  the look which of the two an item is.
- **Check boxes between on and off, switches, flat buttons, trees, groups, split
  views, titles of columns one can press, tool tips** have no model in the parts
  that were measured: a bar in the box, a gauge with a round button in it, an edge
  only under the mouse, the small button with a triangle that points to the rows,
  an etched frame, a carved line, a pressed surface, and a box in the window's
  color.
- **Invalid text field** has red lines, `#C00000`; OPEN LOOK has no color for
  errors. **Links** are blue, and purple once visited, as in the browsers of the
  time.

## Measuring again {#measuring}

`libopenlooklook/tools/measure/` holds what the values were measured with: a
container with XView and olwm, a program that shows their controls and windows,
and the scripts that run it without a screen or a network. The packages come from
Debian's archive of old ones and are checked against their sums. XView runs with
32 bits only, which a computer with an x86 processor can do:

```sh
cd libopenlooklook/tools/measure
docker build --platform linux/386 -t open-look-measure .
./run.sh ~/measure > ~/measure.txt     # needs Python with Pillow
```

The text shows the parts of the pictures the values were read from, one letter for
each pixel; its first line says which letter is which color. The container's user
has the ID 1000; `--build-arg UID=$(id -u)` gives it another one.
