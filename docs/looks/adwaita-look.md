# The Adwaita look

`libadwaitalook` draws NewGUI's controls and window frames as GNOME draws those
of its applications, light and dark. Its ID is `adwaita`, its display name
"Adwaita". It needs only the core drawing profile (conformance level C1), so it
runs on every backend of NewGUI.

**Typical operating system:** Fedora Workstation and other Linux distributions
with an unchanged GNOME.

![NewGUI's gallery in the look Adwaita: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-adwaita-light.png)

The picture shows NewGUI's own font: pictures of the gallery are drawn without a
desktop, so there is no [font of its settings](#fonts) to take.

The values below were measured in Fedora 43 with GTK 4.20.4 and libadwaita
1.8.8, from the computed style of GTK 4 widgets and from their rendered pixels.
The code is written from these numbers. It contains no style sheet, image or
icon of libadwaita, which is under the LGPL-2.1-or-later.

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libadwaitalook_plugin`,
the file `ngui-look-adwaita.so` and the look `adwaita`.

## Surfaces {#surfaces}

Nearly every surface and line is the text color at a low opacity over what lies
below. The look computes them from the palette in the same way:

| Part | Opacity of the text color |
| --- | --- |
| Button: at rest, under the mouse, pressed or on, on and under the mouse | 10 %, 15 %, 30 %, 35 % |
| Flat button: under the mouse, pressed, on, on and under the mouse | 7 %, 16 %, 10 %, 13 % |
| Check box, radio button and switch that are off: at rest, under the mouse, pressed | 15 %, 20 %, 25 % |
| Text field and spinner: at rest and under the mouse, disabled | 10 %, 5 % |
| Button of a spinner, over the field: line beside it, under the mouse, pressed | 10 %, 7 %, 16 % |
| Title of a column | 40 % |
| Border, separator, trough of sliders and progress bars | 15 % |
| Selected row of a sidebar, open title of a menu bar | 10 % |
| Row under the mouse: list, sidebar | 4 %, 7 % |
| Thumb of a scroll bar: at rest, under the mouse, pressed | 20 %, 40 %, 60 % |

What is disabled has half its opacity.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Window, text | `#FAFAFB`, `#323236` | `#222226`, `#FFFFFF` |
| Lists and documents, text | `#FFFFFF`, `#333337` | `#1D1D20`, `#FFFFFF` |
| Menu, selected item | `#FFFFFF`, `#EBEBEB` | `#36363A`, `#4A4A4D` |
| Title bar active, inactive | `#FFFFFF`, `#FAFAFB` | `#2E2E32`, `#222226` |
| Tool tip | `#323236` | `#07070C` |
| Text field with an error | `#F4E1E2` | `#382D30` |
| Error, success | `#C30000`, `#007C3D` | `#FF938C`, `#78E9AB` |

The accent is GNOME's blue `#3584E4`, or any color the application or the
system names:

| Part | Color |
| --- | --- |
| Default button, marks, switches, filled part of bars | the accent; under the mouse with 10 % white over it, pressed with 20 % black |
| Selected row of a list | the accent at 25 %, with the usual text |
| Selected text | the accent at 28 % |
| Links, focus ring (at 50 %) | the accent with its lightness in the color space OKLab at most 0.5 (light) or at least 0.85 (dark): `#0461BE`, `#81D0FF` |

## Sizes {#sizes}

In pixels at the theme's font of 11 pt (14.67 pixels). Sizes of controls follow
the font in use, rounded to whole pixels; lines, radii and bars do not.

| Part | Size |
| --- | --- |
| Button, drop-down, text field | 34 high, radius 9, no border |
| Focus ring | 2 wide, inside the control's edge; around marks and switches with a gap of 1, around the default button outside it with a gap of 1 |
| Check box, radio button | 20, ring 2; the check box has radius 6 |
| Switch | 46 x 26, knob 3 from the edge |
| Slider | bar 4, thumb 20 |
| Progress bar | 8 |
| Tab header | 37, line of the selected tab 4 |
| Group frame | radius 12 |
| Menu | radius 15, selection 6 in from the sides, radius 9 |
| Scroll bar | thumb 8; over the content 3 until the mouse is on it |
| Window, title bar | radius 15 at every corner; 47 high, buttons 24 wide, 37 apart: minimize, maximize, close |

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of GNOME's settings,
as the theme does: Adwaita Sans in a GNOME left as it is, Ubuntu Sans in
Ubuntu. NewGUI asks the desktop for them and takes the family, not the size.
Where the desktop names no font, or one that is not installed, NewGUI's Noto
Sans stays.

A program switches this with `Application::set_system_fonts()`, the user with an
environment variable:

| `NGUI_SYSTEM_FONTS` | Fonts |
| --- | --- |
| `look` (default) | as the look wants it: the desktop's with Adwaita |
| `off` | NewGUI's in every look |
| `on` | the desktop's in every look, also in Yaru |

Labels of buttons and titles of columns are bold, those of groups are not.

## Differences from the theme {#differences}

- **Scroll bar** 16 wide instead of 24: NewGUI takes the width from the content of
  lists with columns.
- **Room for the ring of the default button.** The button leaves the 3 pixels free
  on every side also without the focus, so that nothing moves when it gets it.
- **Font size** is NewGUI's, not that of GNOME's settings.
- **Animations.** Changes of state are immediate, as in every look.

## Measuring again {#measuring}

`libadwaitalook/tools/measure/` holds what the values were measured with: a container
with a fixed version of Fedora and a program that shows every control in every
state, without a screen. It writes sizes, colors and pictures:

```sh
docker build --build-arg UID="$(id -u)" -t adwaita-measure libadwaitalook/tools/measure
libadwaitalook/tools/measure/run.sh build/measure     # light.txt, dark.txt, *.png
```

For a newer libadwaita, change the version of Fedora in the `Dockerfile` and
compare the text files.
