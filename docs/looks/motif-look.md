# The look Motif

`libmotiflook` draws NewGUI's controls as Motif draws its own, in the colors of
the Common Desktop Environment (CDE), and its window frames as Motif's window
manager mwm. It was the look of the commercial Unix desktops of the nineties:
beige windows, slate fields, teal menus, and every control a surface between a
light and a dark line. Its ID is `motif`, its display name "Motif". It needs
only the core drawing profile (conformance level C1), so it runs on every
backend of NewGUI.

**Typical operating system:** commercial Unix with CDE: Solaris, HP-UX and AIX.

![NewGUI's gallery in the look Motif: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-motif-light.png)

The values below were measured in Ubuntu 26.04 with Motif 2.3.8, from the
rendered pixels of Motif's widgets and of mwm's window frame. The colors are
those of CDE's default palette, and Motif was set up as CDE's session does it:
with thin edges, tabs, and check marks in its toggles. The code is written from
these numbers. It contains no code, image or icon of Motif or CDE, both of which
are under the LGPL.

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libmotiflook_plugin`,
the file `ngui-look-motif.so` and the look `motif`.

CDE's default palette has one variant: the look shows it also when the system
or the application asks for a dark one. CDE has dozens of other palettes, dark
ones among them; the look does not offer them.

## Surfaces {#surfaces}

A control is a surface of one color with an edge of one pixel. Raised, the edge
is light above and at the left and dark below and at the right. Sunken, it is
the other way round, and the surface is darker. The corners two lines share
belong to the ones above and at the left.

Motif derives light, dark and pressed from the color of the surface. The look
does the same with straight lines through the measured colors, which they meet
to 1.5 of 255:

| Shade | From the surface's color |
| --- | --- |
| Light edge | 49.8 % + 10.3 % · brightness of the way to white |
| Dark edge | 38.5 % + 21.7 % · brightness of the color |
| Pressed surface, grooves | 85 % of the color |

The brightness is three quarters of the mean of red, green and blue and one
quarter of what the eye sees (30, 59 and 11 %). Text is black on a surface
brighter than 70 % and white on the others.

## Colors {#colors}

| Part | Surface | Light | Dark | Pressed |
| --- | --- | --- | --- | --- |
| Windows, controls | `#C6B2A8` | `#E7DEDA` | `#6B605B` | `#A8978F` |
| Menus, menu bars | `#4992A7` | `#ADCED8` | `#244953` | `#3E7C8E` |
| Text fields, lists | `#686F82` | `#BABDC6` | `#32353E` | |
| Active window, focus, radio button that is on | `#EDA870` | `#F8D9C0` | `#7E593B` | |
| Inactive window | `#999999` | `#D2D2D2` | `#4F4F4F` | |

| Part | Color |
| --- | --- |
| Text on windows and controls, check mark | `#000000` |
| Text of menus, fields, lists and title bars | `#FFFFFF` |
| Disabled text | the dark shade of what it stands on |
| Selected row, its text | `#FFFFFF`, `#686F82` |
| Tool tip | `#C6B2A8`, `#000000` |

The accent of the system takes the place of the orange. The other colors stay.

## Sizes {#sizes}

In pixels at 10 pt (13.3 pixels). Sizes of controls follow the font in use,
rounded to whole pixels; lines and bars do not.

| Part | Size |
| --- | --- |
| Button | 28 high, with the line of the focus around it |
| Drop-down | 30 high; its sign is a raised bar of 16 × 6, 8 from the edge |
| Text field | 34 high |
| Check box, radio button | 16, 20 |
| Slider | thumb 30 × 13 with a line across its middle |
| Progress bar | 15 |
| Bar of a tab view | 44; edges of 2, corners cut off by 7 |
| Menu | items 26 high, box of the check mark 10, label 21 from the edge |
| Scroll bar | 13, with arrows at both ends |
| Window frame | 7 on every side: two lines, the surface, one line towards the content |
| Title | 22 high, buttons of 22; the corners of the frame reach 29 along its edges |

The focus is a line of one pixel around the control, in a row that it always
keeps free. The mouse alone changes nothing. Nothing has a shadow.

## Window frame {#frame}

mwm has no button that closes a window: the one at the left opens the window's
menu, and a double click on it closes. Here a click closes. The other two
minimize (a small square) and maximize (a large one). The frame resizes the
window; two lines across it mark where a corner begins, which moves two edges.
They are missing when the window cannot be resized.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; it was measured with Noto Sans of 10 pt. How a program or the user
switches this is described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **Drop-downs** have the color of menus. Motif's have that of the window, but
  NewGUI writes their text in the color of the menus' text, which could not be
  read there.
- **Default button** has the size of the others, with Motif's second edge inside
  it. Motif's is 10 pixels larger.
- **Groove of a slider** is as thin as NewGUI's slider makes it; in Motif the
  thumb lies inside.
- **Button at the left** closes the window. mwm opens the window's menu with it,
  and closes only at a double click: NewGUI has no button for that menu.
- **Title** is 22 high, a line of the font and four pixels. In the measured
  window it is 17, because mwm there used a smaller, fixed font; the symbols
  keep their distance from the buttons' edges.
- **Between on and off**, and disabled: Motif draws every other pixel. The look
  draws the mean of the two colors, and disabled text in the dark shade without
  the light one beside it.
- **Focus of a check box** is marked around the box alone, not around its label
  too: NewGUI draws the label on its own.
- **List with the focus** has the orange line in place of its edge.
- **Spinner** has its arrows inside the edge of the field, and NewGUI's signs in
  them.
- **Selected text** lies on the dark shade of the field. Motif exchanges the
  colors of field and text, but NewGUI keeps the text's.
- **Flat buttons** show their edge under the mouse. A button without any sign
  could not be found.
- **Titles of columns** look like buttons, **switches** like a short slider, in
  the accent when on. Motif has neither.
- **Invalid text field** has a dark red line around it, `#A00000`; Motif has no
  color for errors. **Links** have the text's color.
- **Radio items of a menu** have a check mark: NewGUI does not tell the look
  which of the two an item is.

## Measuring again {#measuring}

`libmotiflook/tools/measure/` holds what the values were measured with: a
container with the packages of Ubuntu 26.04 of a fixed day, a program that shows
Motif's controls, and the scripts that run it and mwm without a screen. They
write pictures and the colors in them:

```sh
cd libmotiflook/tools/measure
docker build --build-arg UID="$(id -u)" -t motif-measure .
./run.sh ~/measure > ~/measure.txt     # needs Python with Pillow
```

For a newer version, change the day (`SNAPSHOT`) in the `Dockerfile` and compare
the text files.
