# The look Clearlooks

`libclearlookslook` draws NewGUI's controls as the theme Clearlooks-Phenix draws
those of GTK 3, and its window frames as the window manager Marco draws them
with that theme. Clearlooks was the default theme of GNOME 2, Clearlooks-Phenix
carries it on for GTK 3: glossy gray surfaces with an edge in their middle, and
a pale blue accent. Its ID is `clearlooks`, its display name "Clearlooks". It
needs only the core drawing profile (conformance level C1), so it runs on every
backend of NewGUI.

**Typical operating system:** Linux distributions with GNOME 2, such as Fedora
Core 5.

![NewGUI's gallery in the look Clearlooks: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-clearlooks-light.png)

The values below were measured in Ubuntu 24.04 with Clearlooks-Phenix 7.0.1 and
Marco 1.26.2, from the rendered pixels of GTK's widgets and of Marco's window
frame. The code is written from these numbers. It contains no code, image or
icon of the theme or of Marco, both of which are under the GPL.

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libclearlookslook_plugin`,
the file `ngui-look-clearlooks.so` and the look `clearlooks`.

The theme has one variant, a light one: the look shows it also when the system
or the application asks for a dark one.

## Surfaces {#surfaces}

A glossy surface is two gradients, one above the other, with an edge between
them in the middle. Buttons, column titles, tabs, thumbs and the title bar have
it; in a vertical scroll bar it goes from left to right. Buttons have one more
line inside their border. Below the border of buttons, text fields, switches and
progress bars lies a light row of pixels, `#F8F7F7`, that sinks them into the
window.

What is blue in the theme belongs to its selection color, the accent. With
another accent the look makes the same step from that one, in lightness and
saturation (HSL), so that they stay together:

| Part | With the theme's blue | Lightness of another accent |
| --- | --- | --- |
| Selected text | `#86ABD9` | the accent |
| Selection of a list, a menu and a menu bar | `#A4C2E8` to `#84A9D9` | 113 % to 99 % |
| Its border in menus, cap of the selected tab | `#4B6E9B`, `#ADC9EB` to `#99B9E3` | 66 %, 116 % to 108 % |
| Row of a list under the mouse | `#E1ECFA` to `#CFE0F6` | 135 % to 129 % |
| Thumb of a switch and of a scroll bar | `#A1C0E6` to `#9DBDE5`, `#97B9E2` to `#92B5E0` | 111 % to 105 % |
| Its border: switch, scroll bar | `#6688B2`, `#5982B6` | 80 %, 77 % |
| Switch that is on | `#4E709C` to `#C5D9F2` | 67 % to 125 % |
| Progress bar, its border | `#A3C1E7` to `#8FB1DD`, `#6688B2` | 112 % to 104 %, 80 % |
| Filled part of a slider, its border | `#8EB2DF`, `#597BA6` | 104 %, 73 % |
| Border with the focus | `#5C7CA3` | 73 % |
| Button with the focus, its dots | `#E7EEF6` to `#D1DBE7`, `#869CB9` | 136 % to 125 %, 91 % |
| Border of the default button, the line inside it | `#4B6E99`, `#D1DFF0` | 65 %, 128 % |
| Check box under the mouse | `#C9DAEF` | 125 % |
| Title bar, first and last row, line around it | `#98B9E2` to `#79A1D1`, `#B2CCED`, `#4E76A8`, `#455D7C` | 108 % to 94 %, 118 %, 70 %, 55 % |
| Title button | `#9DBCE4` to `#779FD0` | 110 % to 93 % |

Text on the accent is white; on another accent white or dark, whichever can be
read better.

## Colors {#colors}

| Part | Color |
| --- | --- |
| Window, text, disabled text | `#EDECEB`, `#1A1A1A`, `#A9A5A2` |
| Border of a control, disabled | `#918E8C`, `#A9A5A2` |
| Button | `#FCFCFC` to `#FBFAFA`, `#F6F5F4` to `#E9E8E7` |
| Button under the mouse | `#FFFFFF`, `#F6F5F5` to `#EDECEC` |
| Button pressed or on | `#D8D6D4` to `#CECBC9`, `#C8C6C3` to `#C3C0BE` |
| Disabled button | `#F6F5F5` to `#EFEFEE`, `#EAE9E8` to `#E5E3E2` |
| Text field, the shade at its top | `#FFFFFF`, `#E4E3E1` |
| Check box, its border, the radio button's | `#FFFFFF`, `#787571`, `#7E7B78` |
| Shade and light around a check box | `#E0DEDD`, `#FBFBFA` |
| Disabled check box, its border and sign | `#EDECEB`, `#A7A3A0`, `#84827E` |
| Thumb of a slider, its border and lines | `#F6F6F5` to `#E7E6E5`, `#868482`, `#6D6A68` |
| Groove of a slider, its border | `#D7D5D3`, `#888481` |
| Trough of a progress bar | `#D6D4D2` |
| Trough of a scroll bar, its border | `#D5D3D1`, `#A29E9B` |
| Button of a scroll bar, its border | `#FCFCFB` to `#F2F2F1`, `#EAE9E8` to `#E2E1DF`, `#888481` |
| List, its text | `#FFFFFF`, `#1A1A1A` |
| Column title, first row, line beside and below | `#F8F7F7` to `#F2F1F0`, `#EDECEB` to `#E4E3E2`, `#FFFFFF`, `#C4C2BF`, `#A9A5A2` |
| Page of a tab view; border of pages, groups and lists | `#F2F1F0`, `#A29E9B` |
| Selected tab, the others, border of a tab | `#FCFCFC` to `#F2F1F0`, `#E6E4E3` to `#CFCDCA`, `#ADAAA7` |
| Menu bar | `#EBEAE9` to `#E4E3E1` |
| Menu, its text, its border, the band around it, disabled text | `#FFFFFF`, `#000000`, `#ADAAA7`, `#BEBBB8`, `#999999` |
| Line around the window, without the focus | `#6D6A68`, `#85827E` |
| Line around its content, at the left, at the right and below | `#FFFFFF`, `#D2D0CE` |
| Title bar without the focus, its title | `#EAE9E8` to `#D5D2D0`, `#6B6A6A` |
| Tool tip | `#F5F5B5`, `#000000` |
| Link | `#1A1A1A` |
| Failure | `#CC0000` |

The theme names no color for success; the look leaves NewGUI's.

## Sizes {#sizes}

In pixels at 10 pt (13.3 pixels). Sizes of controls follow the font in use,
rounded to whole pixels; lines, radii and bars do not.

| Part | Size |
| --- | --- |
| Corners of buttons and fields, of tabs | radius 3, radius 2 |
| Button and drop-down, text field | 33 high, 30 high, with the light row below |
| Check box, radio button | 12 |
| Switch | 78 × 26 and the light row, the thumb takes a half |
| Slider | groove 5, thumb 21 × 13 |
| Progress bar | 18 and the light row, stripes of 17 |
| Bar of a tab view | 32 with the border of the page; tabs that are not selected begin 3 lower |
| Menu | square corners, items 29 high, a band of 2 around it |
| Column title | 24 |
| Scroll bar | 16, with buttons |
| Title bar | 26 with the line around the window, buttons of 20, 24 apart |

The focus is a dotted line inside the border of a button and around a check box.
Text fields and flat buttons change the color of their border instead.

A window has round corners at the top. Its shadow is black at 18 %, 14 wide and
6 larger than the window on every side; without the focus 12 wide and 5 larger.
It was fitted to the measured pixels and stays within 1.7 % of them. Menus have
no shadow.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings, as the theme does; it was measured with Noto Sans of 10 pt. How a
program or the user switches this is described for
[the Adwaita look](adwaita-look.md#fonts). Only the title of a window is bold.

## Differences from the theme {#differences}

- **Tool bars** have the window's color. The theme's have a gradient, but NewGUI
  has no color for them.
- **Links** have the text's color, as in the theme, which tells them by the line
  below them alone.
- **Invalid text field** has a red border. The theme does not mark it.
- **Focus of a check box** is marked around the box alone, not around its label
  too: NewGUI draws the label on its own.
- **Slider and switch with the focus** have a blue border, for which the theme
  shows nothing.
- **Second row of the shade** at the top of a text field, paler than the first,
  is missing: the view that shows the text paints over it.
- **Border of groups** and lists has square corners, the theme's slightly round
  ones.
- **Radio items of a menu** have a check mark: NewGUI does not tell the look
  which of the two an item is.
- **Animations.** Changes of state are immediate, as in every look.

## Measuring again {#measuring}

The look was measured with the tool for themes of GTK 3 that
[the look Menta](menta-look.md#measuring) describes. For Clearlooks:

```sh
docker build --build-arg UID="$(id -u)" -t gtk3-measure libmentalook/tools/gtk3
libmentalook/tools/gtk3/run.sh build/measure Clearlooks-Phenix=Adwaita
```
