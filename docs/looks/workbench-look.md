# The look Workbench

`libworkbenchlook` draws NewGUI's controls and window frames after Workbench, the
desktop of the Amiga, as it looks since AmigaOS 2: four colors, gray windows with
edges one pixel wide, white above and black below, blue for all that is pressed,
chosen or active, a white thumb in a dark trough, menus in black and white, and a
window frame whose title bar turns blue with the focus. Its ID is `workbench`, its
display name "Workbench". It needs only the core drawing profile (conformance level
C1), so it runs on every backend of NewGUI.

**Typical operating system:** AmigaOS 2 and 3, on Commodore's Amiga computers.

![NewGUI's gallery in the look Workbench: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-workbench-light.png)

The values below were measured in AROS, the free rebuild of AmigaOS 3.1, in its
version for the Amiga's processor, from the pixels of the programs that come with it
and show its controls, menus and windows. AmigaOS itself is sold and was not used.
The code is written from these numbers. It contains no code, image or font of AROS or
AmigaOS: the signs are drawn from lines. The name says what the look was measured
from. The look is not made by those who make AmigaOS or AROS, and differs from both
[in many places](#differences).

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libworkbenchlook_plugin`,
the file `ngui-look-workbench.so` and the look `workbench`.

## Surfaces {#surfaces}

An edge is one pixel wide, of which one color lies above and at the left and another
one below and at the right.

| Edge | Color | Surface | Used for |
| --- | --- | --- | --- |
| Raised | light, black | the window's | buttons, drop-downs, check boxes also when they are on, tabs, lists, the frame around a trough |
| Pressed | black, light | blue | the same while pressed, the selected tab |
| Sunken | black, light | the window's | progress bars, radio buttons that are on |
| Double | raised, and sunken inside it | the window's | text fields, groups, pages of tabs, the default button |
| Trough | raised, then a pixel of the window | dark gray | sliders, scroll bars, switches |

Workbench has four colors and mixes them by drawing every other or every fourth pixel
in black. The look draws the color one sees from a distance. These rules give the
colors for the gray of Workbench's windows:

| Shade | From the surface's color |
| --- | --- |
| Light | twice its mean of the way to white, at least 25 % and at most all |
| Trough | half of it: every other pixel black |
| Disabled controls | every color a quarter darker: every fourth pixel black |
| Disabled text and signs | 60 % of the way to black, on a dark surface to white |

The mean is that of red, green and blue.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, controls, lists, text fields | `#AAAAAA` | `#3A3A3A` |
| Light and dark edge | `#FFFFFF`, `#000000` | by the rules above, `#000000` |
| Text, signs, the focus | `#000000` | `#E6E6E6` |
| Pressed, selected text | `#6688BB` | `#3F5F94` |
| Selected rows, title bar with the focus, spot of a radio button, filled part of progress bars and switches | `#6688BB` | `#3F5F94` |
| Thumbs | `#FFFFFF` | `#A0A0A0` |
| Menus | `#FFFFFF` with `#000000` | `#262626` with `#E6E6E6` |
| Selected items of menus | the two exchanged | the two exchanged |

These are the four colors of AmigaOS 2 and 3, which AROS has in its source as well.
On the measured screen the gray is `#999999` and the white `#EEEEEE`.

The accent of the system takes the place of the blue in the row that begins with the
selected rows; text on it is black or white, whichever can be read. What is pressed
stays blue. The dark colors are the look's own.

## Sizes {#sizes}

In pixels with a font of 10 pixels, whose capitals are as high as those of topaz, the
font of Workbench. Sizes of controls follow the font in use, rounded to whole pixels;
lines, scroll bars and window frames do not.

| Part | Size |
| --- | --- |
| Button | 20 high |
| Text field, drop-down | 20 high, or what the text needs |
| Sign of a drop-down | 19 from the right end a carved line; two triangles of 7 × 4 |
| Check box, radio button | 17; the spot of a radio button 11 |
| Slider | 14 high; the thumb 9 wide |
| Marks of a slider | 4 |
| Progress bar | 14 high |
| Switch | 30 × 14 |
| Menu | a line of 1 above and below, of 2 at the sides; items as high as the font and 2 more; the bar of the selected one leaves a pixel free |
| Titles of columns | at least 18 high |
| Scroll bar | 18 |
| Focus | a line of 1, a pixel inside the edge |
| Window frame | 4: an edge, 2 of its color, an edge |
| Title bar | 20; its buttons are as wide |
| Button that resizes a document's window | 18, where the scroll bars meet |

In Workbench the title bar is 7 higher than the font, 15 with topaz of 8 lines. The
look has the height that fits the fonts of today's desktops.

The mouse alone changes nothing but flat buttons. Nothing has a shadow.

## Window frame {#frame}

The title bar lies over the whole width of the frame. At its left end is the button
that closes, with an upright box. At the right end are the one that maximizes, a
window with a small one in its corner, and the one that minimizes, two windows of
which one covers the other. Pressed, a button sinks and keeps its color, but the box
of the first turns gray and the two windows of the second exchange their colors.
What would do nothing is left out; floating windows have the button that closes
alone. The title begins at the left. With the focus the whole frame is blue, without
it gray. A window for documents has the button that resizes in its lower right corner,
over the content, if it is larger than 36 × 36.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings. The font of Workbench, topaz, is not used. How a program or the user
switches fonts is described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **The source:** AROS looks like AmigaOS 3.1 in most places, not in all. A known one
  is the drop-down: AmigaOS has a round arrow at its left, AROS two triangles at its
  right. The look follows AROS, as only that was measured.
- **Surfaces** are plain. Workbench mixes a color by drawing every other pixel, and
  every fourth over what is disabled; the look has the mean color of each.
- **Menus** are those of AmigaOS, which AROS has as a setting; as delivered it draws
  them raised and gray.
- **Drop-downs** open a menu. In Workbench each click shows the next value. Their text
  lies a pixel or two below the middle, where NewGUI puts an item of a menu.
- **Button that minimizes:** Workbench has no such button. The one in its place puts
  the window behind the others, which NewGUI has none for; the look keeps its sign.
- **Resizing:** a window can be resized at every edge of its frame, except where a
  button of the title bar lies. Workbench has only the button in the corner, which
  the look gives to windows for documents.
- **Scroll bars** have an arrow at each end. In Workbench both are at one end.
- **Default button:** it has a second edge like a text field. Workbench has no default
  button.
- **Focus** of a control is a black line inside its edge. Workbench shows it by the
  text cursor alone, which is a blue block there; NewGUI draws the cursor.
- **Selected text** lies on blue, whatever the accent, as NewGUI keeps the text's
  color.
- **Spinner** has NewGUI's signs, not the arrows of a scroll bar.
- **Menu bar:** in Workbench it takes the place of the screen's title while the right
  mouse button is down. In NewGUI it belongs to the window and is always there.
- **Submenus** have a triangle, not two angles. The line between items is NewGUI's,
  not a wave. The keys of an item have no sign of the Amiga key.
- **Radio items of a menu** have a check mark like the others: NewGUI does not tell
  the look which of the two an item is.
- **Dark variant:** the colors are the look's own.
- **Tabs, switches, check boxes between on and off, flat buttons, progress bars,
  trees, titles of columns, split views** have no model in the parts that were
  measured: raised buttons of which one is pressed, a short slider, a bar in the box,
  an edge only under the mouse, a sunken box that fills, a triangle that points to
  the rows, buttons, and a carved line.
- **Invalid text field** has a red line, `#900000`; **links** are blue, and purple
  once visited; **tool tips** have the window's color. None of them has a model.

## Measuring again {#measuring}

`libworkbenchlook/tools/measure/` holds what the values were measured with: a
container with the emulator FS-UAE, and the scripts that start the programs of AROS
without a screen or a network and take their pictures. The emulator is a package of
Ubuntu; AROS comes from its project under the AROS Public License and brings its own
replacement for the Amiga's ROM. It is checked against its sum; the repository
contains neither of them.

```sh
cd libworkbenchlook/tools/measure
docker build -t workbench-measure .    # about a minute
./run.sh ~/measure > ~/measure.txt     # needs Python with Pillow
```

It takes less than a minute. The text shows the parts of the pictures the values were
read from, as the colors of their pixels.

AROS has no releases for the Amiga's processor, only a build of every night, which
its project removes after a while. The `Dockerfile` names the one of 28 December
2026. If that is gone, give it the date and the SHA-256 sum of a later one:

```sh
docker build -t workbench-measure --build-arg AROS_DATE=… --build-arg AROS_SUM=… .
```
