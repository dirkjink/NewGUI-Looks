# The look Enlightenment

`libenlightenmentlook` draws NewGUI's controls as Elementary, the toolkit of the
Enlightenment desktop, draws its own, and its window frames as Enlightenment
draws them: flat surfaces with square corners, light gray or dark, set apart by
their shadows. Its ID is `enlightenment`, its display name "Enlightenment". It
needs only the core drawing profile (conformance level C1), so it runs on every
backend of NewGUI.

**Typical operating system:** AV Linux, since 25; otherwise a desktop to install
on any Linux.

![NewGUI's gallery in the look Enlightenment: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-enlightenment-light.png)

The values below were measured in Ubuntu 26.04 with Enlightenment 0.27.1 and the
Enlightenment Foundation Libraries (EFL) 1.28.1, from the rendered pixels of
Elementary's widgets and of the window frame. The code is written from these
numbers. It contains no code, image or icon of Enlightenment or EFL.

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is
`libenlightenmentlook_plugin`, the file `ngui-look-enlightenment.so` and the
look `enlightenment`.

Enlightenment's theme takes its colors from a palette. The look has two of them:
the light variant is the palette "light", the dark one "default", which
Enlightenment starts with.

## Surfaces {#surfaces}

There are no lines around controls. A button is raised by its shadow, a trough
is darker than the window. While the mouse holds a button, it is a pixel smaller
on every side and its shadow is short. The mouse over a control changes nothing,
but for scroll bars.

The keyboard focus is shown with brackets: a line above and one below the
control, whose ends are bent towards each other. A text field has a line at its
bottom instead.

The accent is gray in the light variant and blue in the dark one. With an accent
of the system both take that one. Text on the accent is `#E0E0E0` or white; on
an accent too light for it, dark.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Window, menu, list | `#D8D8D8` | `#404040` |
| Text, signs | `#505050` | `#A0A0A0` |
| Text on the accent and on what the mouse holds | `#E0E0E0` | `#FFFFFF` |
| Disabled text | `#B8B8B8` | `#505050` |
| Accent | `#778899` | `#3399FF` |
| Button, its text | `#F0F0F0`, `#404040` | `#606060`, `#C0C0C0` |
| Button the mouse holds, its text | `#B8B8B8`, `#000000` | `#505050`, `#FFFFFF` |
| Disabled button, its text | the window's, `#808080` | the window's, `#606060` |
| Text field, trough, check box | `#CCCCCC` | `#303030` |
| The same, disabled | `#D0D0D0` | `#383838` |
| The same while the mouse holds it, selected tab | `#ABABAB` | `#202020` |
| Selected text | half accent, half text field | the same |
| Selected row | the accent | the accent |
| Open menu item, title bar | the accent | `#202020` |
| Title bar without the focus | the window's | the window's |
| Lines | `#B8B8B8` | `#505050` |
| Tool tip | `#878787` | `#181818` |

## Sizes {#sizes}

In pixels at 10 pt (13.3 pixels). Sizes of controls follow the font in use,
rounded to whole pixels; lines and bars do not.

| Part | Size |
| --- | --- |
| Corners | square |
| Button, drop-down | 23 high, with 4 around it for shadow and brackets |
| Strip at the end of a drop-down | 5 |
| Text field | 27 high, line of the focus 3 |
| Brackets of the focus | 4 thick, ends 8 long; around check boxes half of that |
| Check box, radio button | 13 |
| Switch | 88 × 15, knob 15 |
| Slider | groove 4, knob 14 |
| Progress bar | 16 |
| Tab | 27 high, line at its page 5 |
| Menu item | 24 high |
| Scroll bar | thumb 5, under the mouse 15 |
| Title bar | 23 high; middles of the signs 11.5, 40.5 and 63.5 from the edge |

The shadows are black, described as in CSS. They were fitted to the measured
pixels and stay within 2 % of them.

| Shadow of | Down | Blur | Spread | Opacity |
| --- | --- | --- | --- | --- |
| Window | 7 | 13 | 0 | 52 % |
| Window without the focus | 7 | 14 | 0 | 26 % |
| Menu | 11 | 16 | 4 | 15 % |
| Group | 4 | 8 | −1 | 31 % |
| Button | 2 | 7.5 | −0.5 | 21 % |
| Button the mouse holds | 1 | 1.5 | −0.5 | 50 % |
| Disabled button | 1 | 2 | −1 | 21 % |

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; it was measured with Noto Sans of 10 pt. How a program or the user
switches this is described for [the Adwaita look](adwaita-look.md#fonts). Only
the title of a window is bold.

## Differences from the theme {#differences}

- **Default button and buttons that stay on** are in the accent, as the selected
  part of the theme's row of buttons. The theme has neither.
- **Flat buttons** show their surface under the mouse. The theme marks no control
  there, but a flat button without any sign could not be found.
- **Shadow of a button** ends four pixels from it, at the edge of its view.
- **Rows of lists** all have the window's color; every other one is darker in the
  theme. NewGUI does not tell the look the number of a row.
- **Titles of columns** look like buttons. The theme has no list with titles.
- **Group** has its title above the surface, not in a bar at its top.
- **Tabs** are the items of the theme's tool bar, four pixels higher, so that the
  line is clear of the title. The selected title keeps the usual text color.
- **Spinner** has both signs at its end; in the theme there is one at each end.
- **Slider with the focus** has its knob in the accent: the look draws only
  within the knob. The theme puts the brackets around the whole slider.
- **Radio button** that is on and disabled is still filled; in the theme it cannot
  be told from one that is off.
- **Disabled drop-down** has readable text; the theme's is nearly white on gray.
- **Switch** shows "ON" and "OFF" in English; the theme translates them.
- **Check box in between**, the sign of an invalid text field and the red for
  failure are the look's own.
- **Menu** has its whole shadow from the top on; the theme's gets wider
  downwards.
- **Title** stands 15 pixels left of the middle, as in Enlightenment, where the
  window's icon has its place at the left. NewGUI does not hand over an icon.
- **Animations.** Changes of state are immediate, as in every look.

## Measuring again {#measuring}

`libenlightenmentlook/tools/measure/` holds what the values were measured with: a
container with the packages of Ubuntu 26.04 of a fixed day, two programs that
show Elementary's controls, and the scripts that run them, and Enlightenment
itself, without a screen. They write sizes, colors and pictures:

```sh
cd libenlightenmentlook/tools/measure
docker build --build-arg UID="$(id -u)" -t enlightenment-measure .
./run.sh ~/measure > ~/measure.txt     # needs Python with Pillow
```

For a newer version, change the day (`SNAPSHOT`) in the `Dockerfile` and compare
the text files.
