# The look Athena

`libathenalook` draws NewGUI's controls as the Athena widgets draw their own,
and its window frames as the window manager twm. It is the look X11 itself came
with: black on white, a border of one pixel around everything, and no edge that
is raised or sunken. Its ID is `athena`, its display name "Athena". It needs only
the core drawing profile (conformance level C1), so it runs on every backend of
NewGUI.

**Typical operating system:** none of its own: classic X11 on any Unix, such as
the BSDs, in programs like xterm, xedit, xman and xcalc.

![NewGUI's gallery in the look Athena: a file browser with a menu bar, a sidebar, a table and a page of controls, black on white](../images/gallery-athena-light.png)

The values below were measured in Ubuntu 26.04 with libXaw 1.0.16 and twm 1.0.10,
from the rendered pixels of the Athena widgets and of twm's window frame, both in
the configuration they come with. The code is written from these numbers. It
contains no code, image or font of either.

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libathenalook_plugin`,
the file `ngui-look-athena.so` and the look `athena`.

## Two colors {#two-colors}

A control is white with a black border. What it has to say, it says with the
width of the border and with what fills it:

| State | Border | Inside |
| --- | --- | --- |
| At rest | 1 | white |
| Under the mouse, with the focus | 3 | white |
| Pressed | | black, white text |
| On | 1 | black, white text |
| On, under the mouse | 1 | 2 pixels of white, then black |
| Disabled | 1, every other pixel | white, every other pixel of the text |

The dark variant exchanges the two colors, as X's option `-rv` does; the pixels
of a program started with it are exactly the opposite.

Where the original takes black and white in turns, pixel by pixel, the look draws
their mean, `#808080`.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, controls, fields, menus, lists, tool tips | `#FFFFFF` | `#000000` |
| Borders, text, links, selected items and rows | `#000000` | `#FFFFFF` |
| Text of selected items and rows | `#FFFFFF` | `#000000` |
| Disabled, thumb of a scroll bar, progress | `#808080` | `#808080` |
| Selected text, pressed buttons of spinners and columns | `#BFBFBF` | `#404040` |
| Failure | `#A00000` | `#FF6060` |

| Part of the window frame | Color |
| --- | --- |
| Frame, line below the title, active window | `#708090` |
| The same, inactive window | `#808080` |
| Title bar | `#22AA99` |
| Title, buttons | `#D9D9D9` |
| Pattern beside the title, active window | `#7EC2B9`, the mean of the two |

The accent of the system takes the place of the title bar's green blue. On an
accent brighter than 60 % the title is black. The controls stay black and white;
only a list with the focus has the accent.

## Sizes {#sizes}

In pixels. Controls are as high as a line of the font in use and what is around
it; signs are given at 10 pt (13.3 pixels) and scale with the font. Lines and
bars do not.

| Part | Size |
| --- | --- |
| Button | a line and 6 |
| Drop-down | a line and 8; its triangle is 10 wide, 6 from the edge |
| Text field | a line and the room of the wide border |
| Tab | a line and 12; the others begin 2 lower than the selected one |
| Check box, radio button | 14 |
| Slider | groove 8, thumb 12 × 20 |
| Switch | 34 × 16 |
| Progress bar | 16 with its border, a pixel of white inside |
| Scroll bar | 15 with its border, a pixel of white beside the thumb, no arrows |
| Menu | items a line and a quarter high, border 1, no shadow |
| Splitter | a line with a black square of 8 × 8, 10 from its end |
| Window frame | 2 on every side, and 2 between title and content |
| Title | 22 high, with buttons of 16, 3 from its edges |

## Window frame {#frame}

twm's title bar has two buttons: a disc at the left, which minimizes, and nested
squares at the right end, which resize the window. Beside those, at the right,
the look has a button to close (a cross) and one to maximize (a square). The
active window is told by the pattern that fills the title bar beside the title.
The frame resizes the window at every edge and corner.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings. The Athena widgets use a bitmap font of X11, 6 × 13 pixels, which the
values were measured with. How a program or the user switches this is described
for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **Patterns** of every other pixel are drawn as the mean of their two colors:
  what is disabled, the thumb of a scroll bar, the title bar of the active
  window. The frame of the inactive window, black and white in turns, is
  `#808080`.
- **Focus** has the wide border Athena shows under the mouse. Athena itself has
  no sign of it but the cursor of a text field.
- **List with the focus** has a line in the accent in place of its border:
  NewGUI leaves it no room for the wide one.
- **Default button** has a second line inside its border; Athena has no default
  button. **Flat buttons** show their border only under the mouse; Athena has
  none of them.
- **Check boxes and radio buttons** are small toggles beside their label, black
  when on. In Athena the label itself is the toggle and turns black. Between on
  and off, which Athena does not have, they are gray.
- **Drop-downs** have a triangle, so that they differ from buttons, and stay
  white when pressed: NewGUI writes their text in the color of the menus' text.
- **Scroll bars** are 15 wide with their border instead of 16, and have no thumb
  when there is nothing to scroll; Athena's fills the bar then. They move with
  the mouse as NewGUI's do, not by Athena's three buttons.
- **Selected text** lies on a light gray. Athena exchanges black and white, but
  NewGUI keeps the text's color. So do the pressed buttons of **spinners** and
  the pressed titles of **columns**, which are gray for the same reason.
- **Sliders, switches, spinners, tabs, progress bars and titles of columns** have
  no counterpart in Athena. They are made of its parts: the border, the filling,
  and the thumb of the scroll bar.
- **Bars in a column** are a paler gray, so that the text over them can be read.
- **Invalid text field** has a red border, `#A00000` or `#FF6060`; Athena has no
  color for errors. **Links** have the text's color.
- **Close and maximize:** twm has no buttons for them unless the user adds some.
- **Title bar** is 22 high with buttons of 16, for a line of the font in use; the
  measured one is 19 with buttons of 13. A pressed button is filled; twm's
  was not measured.
- **Resizing at the edges:** twm has the button in the title bar and an entry
  of its menu for it, not the edges.
- **Marks of menu items** are check marks, also of radio items: NewGUI does not
  tell the look which of the two an item is.

## Measuring again {#measuring}

`libathenalook/tools/measure/` holds what the values were measured with: a
container with the packages of Ubuntu 26.04 of a fixed day, a program that shows
the Athena widgets, and the scripts that run it and twm without a screen. They
write pictures and the colors in them:

```sh
cd libathenalook/tools/measure
docker build --build-arg UID="$(id -u)" -t athena-measure .
./run.sh ~/measure > ~/measure.txt     # needs Python with Pillow
```

For a newer version, change the day (`SNAPSHOT`) in the `Dockerfile` and compare
the text files.
