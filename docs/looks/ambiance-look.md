# The look Ambiance

`libambiancelook` draws NewGUI's controls as the theme Ambiance draws those of
GTK 3, and its window frames as the window manager Marco draws them with that
theme: Ubuntu's look from 2010 to 2018, light and softly shaded, with dark bars
and menus and an orange accent. Its ID is `ambiance`, its display name
"Ambiance". It needs only the core drawing profile (conformance level C1), so it
runs on every backend of NewGUI.

**Typical operating system:** Ubuntu, from 10.04 to 18.04.

![NewGUI's gallery in the look Ambiance: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-ambiance-light.png)

The values below were measured in Ubuntu 24.04 with light-themes 24.04 and Marco
1.26.2, from the rendered pixels of GTK's widgets and of Marco's window frame.
The code is written from these numbers. It contains no code, image or icon of
the theme, whose artwork is under CC BY-SA 3.0, or of Marco, which is under the
GPL.

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libambiancelook_plugin`,
the file `ngui-look-ambiance.so` and the look `ambiance`.

The theme has one variant, light with dark bars: the look shows it also when the
system or the application asks for a dark one.

## Surfaces {#surfaces}

Buttons, title bars and the filled part of a progress bar get darker downwards;
what is pressed, on or sunk gets lighter. The mouse over a button makes only its
border darker, the focus colors that border. Buttons and text fields have a row
of pixels around their border.

What is orange in the theme belongs to its selection color, the accent. With
another accent the look makes the same step from that one, in lightness and
saturation (HSL), so that they stay together:

| Part | With the theme's orange | Lightness of another accent |
| --- | --- | --- |
| Selection of a list, progress bar's middle | `#F07746` | the accent |
| Selection of a menu, its border | `#F9875A` to `#E66A37`, `#AD512C` | 109 % to 92 %, 70 % |
| Check box that is on, its border | `#C05327` to `#DB7850`, `#B55632` | 75 % to 97 %, 75 % |
| Switch that is on, its border, the thumb's | `#E76B3A` to `#EE7442`, `#873A20`, `#7E3A22` | 93 % to 98 %, 54 %, 52 % |
| Progress bar, its border | `#F47F4F` to `#E86C3A`, `#C25529` | 104 % to 94 %, 76 % |
| Filled part of a slider | `#DF784E` | 97 % |
| Thumb of a scroll bar | `#F08F68` | 111 % |
| Border with the focus: button, field, slider | `#D59C85`, `#E49F84`, `#CA704B` | 112 %, 116 %, 89 % |
| Button that closes a window, under the mouse | `#F78D6C` to `#E04E1B`, `#FC9D82` to `#E65422` | 115 % to 81 %, 123 % to 85 % |

Text and signs on the accent are white; on another accent white or dark,
whichever can be read better.

## Colors {#colors}

| Part | Color |
| --- | --- |
| Window, text, disabled text | `#F2F1F0`, `#4C4C4C`, `#95918C` |
| Button, its border at the side, above, below | `#FDFDFD` to `#EEECEB`, `#B7B7B7`, `#B9B9B9`, `#9D9D9D` |
| Border of a button under the mouse | `#A1A1A1`, `#B9B9B9`, `#959595` |
| Button pressed, on | `#E0E0E0` to `#F2F2F2`, `#CFCFCF` to `#E2E2E2` |
| Disabled button, its border | `#EFEEEE`, `#CACACA` |
| Text field, its text, its border at the side, above, below | `#FAFAFA`, `#3C3C3C`, `#AFAFAF`, `#9C9C9C`, `#BDBDBD` |
| Disabled text field | `#F4F4F4`, `#CFCFCF` |
| Check box, its border at the side | `#F2F2F2` to `#FEFEFE`, `#C4C4C4` |
| Radio button, its border | `#FFFFFF`, `#C8C8C8` |
| Disabled check box, its border and sign | `#EBEBEB`, `#D7D7D7`, `#AAAAAA` |
| Switch that is off, border of its thumb | `#CFCFCF` to `#E5E5E5`, `#919191` |
| Thumb of a slider, its border | `#FAFAFA` to `#EEEEEE`, `#9D9D9D` |
| Groove of a slider | `#DDDDDD`, above `#9E9E9E` |
| Trough of a progress bar | `#D3D3D3` to `#E1E1E1` |
| List, its text | `#FFFFFF`, `#3C3C3C` |
| Column title, line beside and below | `#FFFFFF` to `#FBFBFB`, `#E5E3E1`, `#DCD9D7` |
| Border of pages, groups and lists | `#C9C6C3` |
| Selected tab, its border | `#FEFEFE` to `#F2F1F0`, `#CAC8C5` |
| Menu bar, its text | `#3E3D39`, `#DFDBD2` |
| Open title, its border | `#53514A` to `#43423D`, first row `#706C5F`, `#2E2E2C` |
| Menu, its two lines, disabled text | `#41403B`, `#2F2F2C` and `#474640`, `#8E8B85` |
| Title bar, first row, line around it | `#4D4C47` to `#3C3B37`, `#69675F`, `#3C3B37` |
| Title, without the focus | `#DFDBD2`, `#807D78` |
| Title button, under the mouse, pressed, without the focus | `#92918B` to `#5F5E59`, `#CDCDCD` to `#9B9B9B`, `#75746D`, `#5C5B55` |
| Line around the content of the window | `#ADA9A5` |
| Tool tip | `#323232`, `#FFFFFF` |
| Link | `#007AA6` |
| Success, failure | `#38B44A`, `#DF382C` |

## Sizes {#sizes}

In pixels at 10 pt (13.3 pixels). Sizes of controls follow the font in use,
rounded to whole pixels; lines, radii and bars do not.

| Part | Size |
| --- | --- |
| Corners of buttons, fields and tabs | radius 4 |
| Button, drop-down, text field | 31 high, with the row around the border |
| Check box, radio button | 12 |
| Switch | 80 × 24, corners of radius 5, thumb 39 wide |
| Slider | groove 4, thumb 12 × 16 with a tip |
| Progress bar | 8 with its border |
| Bar of a tab view | 30 with the border of the page |
| Menu | square corners, items 25 high, selection from side to side |
| Column title | 30 |
| Scroll bar | 12, thumb 5, under the mouse 10 |
| Title bar | 30 with the line around the window, disks of 15, their middles 18 apart, the last 17.5 from the edge |

The focus is a dotted line in the accent around a check box. Buttons, text
fields and sliders change the color of their border instead.

A window has round corners at the top. Its shadow is black at 18 %, 14 wide and
6.5 larger than the window on every side; without the focus 12 wide and 5.5
larger. The shadow of a menu is black at 27 %, 14 wide, 1.5 larger than the menu
and 5 lower. They were fitted to the measured pixels and stay within 1.5 % of
them.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings, as the theme does; it was measured with Noto Sans of 10 pt. How a
program or the user switches this is described for
[the Adwaita look](adwaita-look.md#fonts). Only the title of a window is bold.

## Differences from the theme {#differences}

- **Drop-downs** are dark, like the open title of a menu bar; under the mouse
  they are lighter, pressed darker, tones the theme does not have. The theme's
  look like buttons. NewGUI writes their text in the color of the menu's items,
  and Ambiance's menus are dark: the light text could not be read on a light
  button.
- **Default button** has the border of the focus. The theme does not mark it.
- **Tool bars** have the window's color. The theme's are dark with a gradient,
  but NewGUI has no color for them.
- **Text field** has one color; the theme's gets lighter downwards, from
  `#F4F4F4` to `#FEFEFE`. The view that shows the text paints one background.
- **Invalid text field** has a red border. The theme's is red all over with pale
  text; NewGUI keeps the text's color, which could not be read on it.
- **Focus of a check box** is marked around the box alone, not around its label
  too: NewGUI draws the label on its own.
- **Switch with the focus** has a light in the accent around it, for which the
  theme shows nothing.
- **Thumb of a vertical slider** has its tip at the right. Only the horizontal
  one was measured.
- **Scroll bars** lie beside what they scroll, on the window's color; the theme's
  lie on it and hide when the mouse rests.
- **Border of groups** has square corners, the theme's slightly round ones.
- **Shadow below text** and signs, a row of pixels in the theme's bars and
  menus, is missing.
- **Close button** follows another accent, as the rest of the look does; the
  theme's is always orange.
- **Radio items of a menu** have a check mark: NewGUI does not tell the look
  which of the two an item is.
- **Animations.** Changes of state are immediate, as in every look.

## Measuring again {#measuring}

The look was measured with the tool for themes of GTK 3 that
[the look Menta](menta-look.md#measuring) describes. For Ambiance:

```sh
docker build --build-arg UID="$(id -u)" -t gtk3-measure libmentalook/tools/gtk3
libmentalook/tools/gtk3/run.sh build/measure Ambiance=Adwaita
```
