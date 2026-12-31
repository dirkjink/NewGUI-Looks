# The look AfterStep

`libaftersteplook` draws NewGUI's controls and window frames after AfterStep
2.0, a window manager for the X Window System, in the look it starts with: blue
menus that get lighter from left to right, brown for what is active or chosen,
and title bars that get lighter towards their lower right corner, with the title
beside the buttons and a narrow bar below the window. Its ID is `afterstep`, its
display name "AfterStep". It needs only the core drawing profile (conformance
level C1), so it runs on every backend of NewGUI.

AfterStep began as an imitation of NeXTSTEP's desktop; the look of that is
another one: [The look NeXTSTEP](nextstep-look.md).

**Typical operating system:** Linux and BSD with the window manager AfterStep
instead of a desktop, such as Debian 3.1, in which it was measured.

![NewGUI's gallery in the look AfterStep: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-afterstep-light.png)

The values below were measured in Debian 3.1, from the pixels of AfterStep's own
window frames and menus, at rest and pressed. The code is written from these
numbers. It contains no code, theme, image or font of AfterStep. The look is not
made by those who made AfterStep, and differs from it [in many
places](#differences).

AfterStep has no buttons, text fields, lists or tabs: programs bring their own.
All controls are **designed here**, from the surfaces, edges and colors of the
menus and frames.

How to see the look in NewGUI's gallery, and why icons of buttons can be missing
with a plugin, is the same as for [the Yaru look](yaru-look.md#gallery); the
target is `libaftersteplook_plugin`, the file `ngui-look-afterstep.so` and the
look `afterstep`.

## Surfaces {#surfaces}

Each surface is made from one color. It gets from a darker shade of it to a
lighter one, either from left to right or from the upper left to the lower right
corner, where the lines of one color run from the lower left to the upper right
corner.

| Surface | Color | From | To | Direction | Where |
| --- | --- | --- | --- | --- | --- |
| Menu | `#586C7F` | 0.594 | 1.403 | to the right | menus; here also buttons, drop-downs, titles of columns, handles |
| Chosen item | `#665646` | 1 | 0, black | to the right | menus; here also the rows of lists, without edges |
| Title bar | `#665646` | 0.5 | 1.5 | to the corner | the active window; here also the chosen tab, what is on, progress bars |
| Title bar without the focus | `#5C5B66` | 0.5 | 1.5 | to the corner | the other windows; here also grooves of sliders, splitters |
| Pressed | `#665646` | 1 | 1.48 | to the right | the buttons of a window, without edges; here all that is pressed |

The numbers are what the color is multiplied by. Edges make a surface look
raised, lit from the left and above:

| Edge | Factor | Pixels |
| --- | --- | --- |
| Above | 1.2 | two rows; the first pixel of each is 1.44 |
| At the left | 1.2 | one column, and one that is half of it |
| Below | 0.5 | one row; the two above it have a quarter and an eighth of it |
| At the right | 0.5 | one column; the two before it have a quarter and an eighth of it |

The edges of a chosen item are those of half its color, and the bright ones are
gray, `#3D3D3D`. A black line, one pixel wide, goes around windows, menus and,
here, controls.

## Controls {#controls}

| State | A button |
| --- | --- |
| At rest, under the mouse | the surface of a menu, with light text |
| Disabled | the same, with dark text, as a disabled item of a menu |
| Pressed | the pressed surface; the label stays where it is |
| On | the surface of an active title bar, with white text |
| On, disabled | the surface of a title bar without the focus |
| With the focus | a line inside the black one in the color of the label |
| Default button | a black line twice as wide |

Flat buttons, as in tool bars, show nothing of this until the mouse is over
them.

Check boxes and radio buttons are white fields in a black line, with a brown
square or disk. Text fields and lists are white boxes in a black line. With the
focus a brown line lies inside it; that of a list is brown itself. Scroll bars
have a dark lane, `#2E2D33`, and blue handles and buttons; with nothing to
scroll only the lane is left. Tabs that are not chosen have the color of the
window, with edges, since NewGUI writes their labels in the color of the
window's text.

The arrows are that of the button at the left of AfterStep's title bars, five
steps of one pixel. The sign of a submenu is two white dots with a black edge,
as measured. The mark of a chosen item is a square of 8 × 8 in the color of the
label.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows | `#D9DDE1` | `#262D33` |
| Text on them | `#000000` | `#E6E6E6` |
| Lists, text fields | `#FFFFFF` | `#171C21` |
| Disabled text on them | `#868E96` | `#868E96` |
| Marks, line of the focus | `#665646` | `#CCAC8C` |
| Around groups | `#868E96` | `#586C7F` |
| Text on blue and violet | `#E6E6E6` | `#E6E6E6` |
| Disabled text on blue | `#262D33` | `#262D33` |
| Text on brown | `#F5F8FA` | `#F5F8FA` |
| Tool tips and their text | `#332B23`, `#F5F8FA` | the same |

The surfaces are the same in both. The colors of windows, lists and disabled
text on them are chosen. The accent of the system takes the place of the brown;
text on a light one is black, and a chosen row then ends in 0.75 of it instead
of black.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use,
rounded to whole pixels; lines, scroll bars and window frames do not.

| Part | Size | From |
| --- | --- | --- |
| Title bar | 27 | measured |
| Buttons of a window | 16 × 16, 2 from each other, 5 from above, 7 from the right | measured |
| Bar below the window | 7; its ends 27 long | measured |
| Item of a menu | a line of the font, and 6 | measured: 24, with a font of 16 |
| Label of an item | 18 from the left | measured: 24, with a font of 16 |
| Button, drop-down, text field | a line of the font, and 8 | chosen |
| Check box, radio button | 14; the mark 8 × 8 | chosen |
| Slider | the groove 6 high, the handle 11 × 18 | chosen |
| Switch | 36 × 16 | chosen |
| Progress bar | 14 high | chosen |
| Tab | a line of the font, and 6, above the line of the page | chosen |
| Titles of columns | 18 | chosen |
| Scroll bar | 16 | chosen |

## Window frame {#frame}

A black line goes around the window. The title bar lies directly on the content.
At its right end are three signs: the two windows maximize here, the bar
minimizes, the cross closes. They are black with a light shadow a pixel to the
lower right, and have nothing around them. Pressed, a button shows its surface,
and the sign moves by two pixels and loses its shadow. The mouse alone changes
nothing.

The title ends beside the buttons. With the focus it is white, with a pale copy
three pixels further up and to the left; without it, it is light gray with a
dark shadow.

Below the content lies a bar of 7 rows, in three parts, each a surface of its
own in the color of the title bar. It resizes the window: the ends sideways too,
the middle only its height. Nothing else of the frame does. A window that cannot
be resized has the bar as well, but not the button that maximizes. Windows
without a title bar have the line and the bar alone. There is no shadow around
the window.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; labels and titles are plain. How a program or the user switches fonts
is described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **The look and its colors:** only the look and the colors AfterStep 2.0 starts
  with in Debian 3.1 were measured. It brings others, and calculates each set of
  colors from one; other versions of AfterStep look different.
- **The font:** AfterStep writes at 16 pixels, titles in a bold sans-serif font,
  menus in a fixed-width one, bold and slanted when chosen. The sizes here are
  those with a font of 12 pixels, as for the other looks, and all labels are in
  the font of the program.
- **Controls**, as said above: all of them have no model in AfterStep.
- **Items of a menu:** each has a surface with edges in AfterStep. NewGUI's
  menus draw a background only for the chosen one, so that the menu here is one
  surface with edges around it.
- **Titles of menus** and the bar below their items: NewGUI's menus have
  neither, nor the buttons that pin, fold and close them.
- **Disabled items of a menu** get their color from NewGUI, which calculates it
  from that of the menu.
- **The buttons at the left** of the title bar, which change to another window
  and open the window's menu, are missing: NewGUI has no such buttons.
- **The sign with two windows** rolls up the window in AfterStep, which NewGUI
  cannot; there the right button of the mouse maximizes, on the button that
  minimizes. Here the sign belongs to the button that maximizes.
- **A window that cannot be resized** has no button that maximizes here. In
  AfterStep all buttons stay, as does here the bar below.
- **Pressed title bar buttons of a window without the focus** were not measured.
  They are violet here, from the color of its title bar.
- **Focus:** AfterStep's menus show only the chosen item. The line of the focus
  is chosen.
- **Dark variant:** AfterStep has none. The colors of windows and lists are
  chosen; its surfaces are dark already.
- **Accent:** AfterStep's colors are fixed by the chosen set. Here the brown is
  replaced by the system's accent, the blue and the violet stay.
- **Dithering:** AfterStep spreads the rounding of its colors over neighboring
  pixels, so that single ones differ by a few steps.
- **Pressed drop-downs:** only the part with the arrow turns brown, as with the
  other looks, since NewGUI writes the label in the color of the menu's items.
- **The list of windows, the pager and the bar of programs** belong to the
  desktop, not to a program.
- **Sliders:** the part before the value is colored only if the program gives a
  color for it.
- **Progress bars** without a known end do not move: a look gets no course of
  time.
- **Bars in the cells of a list** have a pale tone of the color of progress
  bars, since NewGUI writes text over them.
- **Links** are blue, violet once visited, and lighter in dark colors. AfterStep
  has none.
- **Invalid text field** has a red line, `#B00020`, or `#FF8A8A` in dark colors.
  AfterStep has no color for it.

## Measuring again {#measuring}

`libaftersteplook/tools/measure/` holds what the values were measured with: a
container with packages of Debian 3.1, `controls.py`, which opens windows and
AfterStep's menus, moves the mouse and takes the pictures, and the scripts that
start it without a screen or a network. The packages come from Debian's archive;
`SHA256` has the checksum of each. AfterStep is under the GNU General Public
License, its library under the Lesser one. The repository contains nothing of
it.

```sh
cd libaftersteplook/tools/measure
docker build -t afterstep-measure .          # downloads the packages
./run.sh ~/measure > ~/measure.txt          # needs Python with Pillow
```

The text shows the parts of the pictures the values were read from, a character
for each pixel, with the colors below. The pixels of window frames, menus and
window buttons in the look's tests are from these pictures.
