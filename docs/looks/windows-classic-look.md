# The look Windows Classic

`libwindowsclassiclook` draws NewGUI's controls and window frames as Windows
drew its own before Windows XP: gray surfaces whose edges are two lines of light
and shade, white fields, and a title bar that goes over from navy to light blue.
Its ID is `windows-classic`, its display name "Windows Classic". It needs only
the core drawing profile (conformance level C1), so it runs on every backend of
NewGUI.

**Typical operating system:** Windows 95, 98, Me, NT 4.0 and 2000; later ones up
to Windows 7 offered it as "Windows Classic".

![NewGUI's gallery in the look Windows Classic: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-windows-classic-light.png)

The values below were not measured in Windows, but in Wine 10.0 in Ubuntu 26.04,
which draws the same controls without a theme: from the rendered pixels of a
small program that shows them. Where Wine departs from Windows, so does the look.
The colors and the sizes one can set in Windows are those of the scheme "Windows
Standard" of Windows 2000; Wine comes with others, and the program sets them. The
code is written from these numbers. It contains no code, image or font of Windows
or of Wine, which is under the LGPL.

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libwindowsclassiclook_plugin`,
the file `ngui-look-windows-classic.so` and the look `windows-classic`.

## Surfaces {#surfaces}

An edge is two lines, of which each has one color above and at the left and
another one below and at the right. The latter have the corners they share.

| Edge | Outer line | Inner line | Used for |
| --- | --- | --- | --- |
| Button | light, darkest | surface, dark | buttons, sliders, tabs and their page, titles of columns |
| Window | surface, darkest | light, dark | windows, the buttons and thumbs of scroll bars, spinners and drop-downs |
| Pressed | darkest, light | dark, surface | buttons that are pressed or on |
| Field | dark, light | darkest, surface | text fields, lists, check boxes, pressed buttons of a window |
| Sunken line | dark, light | | progress bars, open titles of a menu bar |

Windows has a color of its own for each. The look takes them from the surface, so
that a dark window has edges too; for the gray of Windows 2000 the rules give the
measured colors:

| Shade | From the surface's color |
| --- | --- |
| Light | 130 % of its mean of the way to white, at least 25 % and at most all |
| Dark | a gray of 61.7 % of its mean |
| Darkest | a gray of 30.9 % of its mean |
| Scroll bars, buttons that are on | the middle between surface and light |
| Disabled | the dark shade, with the light one a pixel to the lower right; on a dark surface 40 % of the way to white, with the darkest shade |

The mean is that of red, green and blue.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, controls, menus | `#D4D0C8` | `#3C3A36` |
| Light, dark and darkest edge | `#FFFFFF`, `#808080`, `#404040` | by the rules above |
| Scroll bars, buttons that are on | `#EAE8E4` | by the rules above |
| Text fields, lists | `#FFFFFF` | `#24231F` |
| Text, signs, dots of the focus | `#000000` | `#E8E6E0` |
| Active title bar, selected rows and items, progress | `#0A246A`, white text | `#2F55A8`, white text |
| Active title bar at the right | `#A6CAF0` | 60 % of the way to white |
| Inactive title bar, at the right, its text | `#808080`, `#C0C0C0`, `#D4D0C8` | `#4E4C48`, 60 % of the way to white, `#D4D0C8` |
| Tool tip | `#FFFFE1`, `#000000` | the same |

The accent of the system takes the place of the navy, with black text when it is
bright. The dark colors are the look's own.

## Sizes {#sizes}

In pixels at 8 pt (10.7 pixels). Sizes of controls follow the font in use,
rounded to whole pixels; lines, bars and window frames do not.

| Part | Size |
| --- | --- |
| Button, drop-down, text field | 23, 21, 21 high |
| Button of a drop-down | 16 wide, arrow of 7 × 4 |
| Check box, radio button | 13, 12, in a square of 17 with the dots of the focus |
| Slider | channel of 4, thumb 11 × 21 with a tip, marks of 3 |
| Progress bar | 16 high; blocks of 8 with gaps of 2 |
| Bar of a tab view | 22; the selected tab is 2 higher than the others |
| Menu | items 17 high, label 18 from the edge |
| Titles of columns | 17 high |
| Sign of a tree | a box of 9 |
| Scroll bar | 16, with buttons at both ends |
| Window frame | 4 on every side, 3 when it cannot be resized |
| Title bar | 18 and a pixel below it; buttons of 16 × 14, 2 from its edges |
| Title bar of a floating window | 15; one button of 11 × 11 |

The mouse alone changes nothing but flat buttons. Nothing has a shadow.

## Window frame {#frame}

At the right of the title bar are the buttons that minimize, maximize and, after
a gap of 2, close. A button the window does without is gray; minimize and maximize
are left out when it has neither. The colors of the title bar go over into each
other up to 2 pixels before the buttons. The frame resizes the window; its corners
reach 23 along the edges.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings, titles of windows in bold; it was measured with Tahoma of 8 pt, as Wine
carries it. How a program or the user switches this is described for
[the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **Title bars** have no icon at the left, which opens the window's menu in
  Windows: NewGUI has neither for it.
- **Buttons of maximized windows** keep the sign for maximize. Windows shows two
  windows instead; NewGUI does not tell the look that a window is maximized.
- **Signs of the title bar** are drawn from lines. In Windows and Wine they are
  letters of a font.
- **Dark variant:** Windows had none but those for high contrast. The colors are
  the look's own.
- **Scroll bars**, buttons that are on, and the thumb of a slider that is held or
  disabled: Windows draws every other pixel in the light color. The look draws the
  mean of the two.
- **Focus of a check box** is marked around the box alone, not around its label:
  NewGUI draws the label on its own.
- **Selected text** lies on a light tone of the navy. In Windows it is white on
  navy, but NewGUI keeps the text's color.
- **Selected rows** stay navy when the list has not the focus. Windows shows those
  of trees and tables in gray then.
- **Trees** have no dotted lines between their rows: NewGUI has no part for them.
- **Spinner** has its buttons beside each other, with NewGUI's signs. In Windows
  they are arrows above each other.
- **Thumb of a slider** always has its tip below or at the right. In Windows it
  points to where the marks are.
- **Color of a slider** shows in the channel when the application asks for one.
  Windows has none.
- **Edge of a split view** has a line at each side. In Windows it is bare and
  could not be found.
- **Switches** look like a field with a button in it, navy when on; Windows has
  none.
- **Invalid text field** has a red line around it, `#C00000`; Windows has no color
  for errors. **Links** are blue, and purple once visited, as in the browsers of
  the time; this was not measured.
- **Radio items of a menu** have a check mark, not a dot: NewGUI does not tell the
  look which of the two an item is.

## Measuring again {#measuring}

`libwindowsclassiclook/tools/measure/` holds what the values were measured with: a
container with the packages of Ubuntu 26.04 of a fixed day, a program for Windows
that shows its controls and windows, and the scripts that run it in Wine without a
screen. They write pictures and, as letters, the pixels in them:

```sh
cd libwindowsclassiclook/tools/measure
docker build --build-arg UID="$(id -u)" -t windows-classic-measure .
./run.sh ~/measure > ~/measure.txt     # needs Python with Pillow
```

For a newer version, change the day (`SNAPSHOT`) in the `Dockerfile` and compare
the text files.
