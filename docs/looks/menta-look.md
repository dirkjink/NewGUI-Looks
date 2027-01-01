# The look Menta

`libmentalook` draws NewGUI's controls as the theme Menta draws those of GTK 3,
and its window frames as Marco draws them with that theme: a look of the MATE
desktop with gray, softly shaded surfaces and a pale green. Its ID is `menta`,
its display name "Menta". It needs only the core drawing profile (conformance
level C1), so it runs on every backend of NewGUI.

**Typical operating system:** Linux distributions with an unchanged MATE, whose
default theme it is.

![NewGUI's gallery in the look Menta: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-menta-light.png)

The values below were measured in Ubuntu 24.04 with Menta 3.22.24 and Marco
1.26.2, from the rendered pixels of GTK's widgets and of Marco's window frame.
The code is written from these numbers. It contains no code, image or icon of
the theme or of Marco, which are under the GPL.

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libmentalook_plugin`,
the file `ngui-look-menta.so` and the look `menta`.

The theme has a light variant only: the look shows it also when the system or
the application asks for a dark one.

## Surfaces {#surfaces}

Buttons and text fields have a row of pixels around their border. Below a button
at rest it is dark, which raises it; below a pressed one and a text field it is
light, which sinks them. With the focus it becomes the light around a ring.

What is green in the theme belongs to its selection color, the accent. With
another accent the look makes the same step from that one, in lightness and
saturation (HSL), so that they stay together:

| Part | With the theme's green | Tone of another accent |
| --- | --- | --- |
| Selection, progress, slider | `#ACCD8A` | the accent |
| End of a menu's selection | `#92B76D` | 85 % |
| Row under the mouse | `#E0F0CF` | 130 % |
| Ring of a button, its inner line | `#3AC5A0`, `#0A8752` | 74 %, 42 % |
| Border of a text field with the focus | `#18A569` | 55 % |
| Check mark | `#6B8A4C` | 62 % |
| Switch that is on, its border | `#5A7D60`, `#2E3F1C` | 63 %, 27 % |
| Link | `#61BF00` | 56 % |

Text on the accent is the theme's dark green, `#3E473E`; on another accent dark
or white, whichever can be read better.

## Colors {#colors}

| Part | Color |
| --- | --- |
| Window, text, disabled text | `#D4D4D4`, `#2C2C2C`, `#7F7F7F` |
| Button, its border at the side | `#F1F1F1` to `#DEDEDE`, `#989898` |
| Button under the mouse | `#FEFEFE` to `#EBEBEB` |
| Button that is on | `#ABABAB` to `#BEBEBE`, `#858585` |
| Disabled button | `#CACACA`, `#B1B1B1` |
| Text field, its border and inner shade | `#EFEFEF`, `#8C8C8C`, `#D1D1D1` |
| Disabled text field | `#CACACA` |
| Check box, its border at the side | `#D4D4D4` to `#C0C0C0`, `#A0A0A0` |
| Switch that is off | `#C0C0C0` to `#CECECE`, `#8B8B8B` |
| Thumb of a slider | `#A5A5A5` to `#7C7C7C`, `#6E6E6E` |
| Groove of a slider | `#B0B0B0`, `#909090` |
| Trough of a progress bar | `#BDBDBD` to `#CBCBCB`, `#AEAEAE` |
| List, sidebar | `#F7F7F7`, `#DADADA` |
| Column title | `#F9F9F9` to `#EAEAEA`, first row `#E3E3E3` |
| Menu, its border | `#EAEAEA`, `#AEAEAE` |
| Menu bar, open title | `#D4D4D4` to `#CCCCCC`, `#D3D3D3` to `#AEAEAE` |
| Page of a tab view, its border | `#EAEAEA`, `#AEAEAE` |
| Selected tab, others | `#FAFAFA` to `#EAEAEA`, `#CCCCCC` to `#D4D4D4` |
| Trough of a scroll bar, across | `#D0D0D0` to `#E0E0E0` |
| Thumb of a scroll bar, across | `#CACACA` to `#AAAAAA`, `#8A8A8A` |
| Title bar, first row | `#E7E7E7` to `#D4D4D4`, `#FFFFFF` |
| Line around the window, without the focus | `#6A6A6A`, `#7F7F7F` |
| Tool tip | `#F5F5B5` |
| Success, failure | `#4E9A06`, `#CC0000` |

## Sizes {#sizes}

In pixels at 10 pt (13.3 pixels). Sizes of controls follow the font in use,
rounded to whole pixels; lines, radii and bars do not.

| Part | Size |
| --- | --- |
| Corners of buttons and fields | radius 3 |
| Button, drop-down | 34 high, with the row around the border |
| Text field | 32 high, with that row |
| Check box, radio button | 12 |
| Switch | 48 × 26 |
| Slider | groove 5, thumb 18 |
| Progress bar | 18 |
| Bar of a tab view | 30, inside the border of the page |
| Menu | square corners, items 31 high, selection from side to side |
| Column title | 22 |
| Scroll bar | 14, thumb as wide, a button at each end |
| Title bar | 30 high, disks of 17, their middles 28 apart, the last 18.5 from the edge |

A window has a line around its edge and round corners at the top. Its shadow is
black at 19 %, 15 wide and 6 larger than the window on every side; without the
focus 13 wide and 5 larger. It was fitted to the measured pixels and stays
within 1 % of them.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings, as the theme does; it was measured with Noto Sans of 10 pt. How a
program or the user switches this is described for
[the Adwaita look](adwaita-look.md#fonts). Only the title of a window is bold.

## Differences from the theme {#differences}

- **Pressed buttons** look like one that is on. The theme's look like one under
  the mouse, so that a click does not show.
- **Text field** has one color; the theme's gets lighter downwards, from
  `#DCDCDC` to `#F4F4F4`. The view that shows the text paints one background.
- **Invalid text field** has a red border, for which the theme has no sign.
- **Spinner** has the border of a text field, and its signs have the text's
  color. The theme gives it a plain border, its focus another green, and takes
  blue signs from the desktop's icons.
- **Thumbs** of sliders and switches have a gradient; the theme's look like
  turned metal. The focus colors a slider's thumb and lights a switch, for which
  the theme shows nothing.
- **Progress bar** has no stripes.
- **Text of tabs.** The titles of tabs have the usual text color; the theme shows
  them in gray, `#6F6F6F`.
- **Text of a drop-down** stands about two pixels above the middle: NewGUI takes
  its margins before the look is set.
- **Radio items of a menu** have a check mark: NewGUI does not tell the look
  which of the two an item is.
- **Tool bars** have the window's color; the theme gives them a gradient of
  their own, but NewGUI has no color for them.
- **Links** are hard to read on the window's gray, in the theme as in the look.
- **Animations.** Changes of state are immediate, as in every look.

## Measuring again {#measuring}

`libmentalook/tools/gtk3/` holds what the values were measured with, for this look and the
others made after a theme of GTK 3: a container with the packages of Ubuntu 24.04
of a fixed day and two programs that show every control in every state and the
frame of a window, without a screen. They write sizes, colors and pictures:

```sh
docker build --build-arg UID="$(id -u)" -t gtk3-measure libmentalook/tools/gtk3
libmentalook/tools/gtk3/run.sh build/measure Menta=mate     # *.txt, *.png
```

For a newer Menta, change the day (`SNAPSHOT`) in the `Dockerfile` and compare
the text files.
