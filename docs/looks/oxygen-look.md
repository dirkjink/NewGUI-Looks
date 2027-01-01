# The look Oxygen

`liboxygenlook` draws NewGUI's controls as KDE's style Oxygen draws those of Qt,
and its window frames as Oxygen's decoration draws them in KWin. Oxygen was the
look of KDE Plasma 4 and still comes with Plasma: soft gray surfaces that stand
out of the window or are sunk into it, and a glow around what is under the
mouse. It has a light and a dark variant. Its ID is `oxygen`, its display name
"Oxygen". It needs only the core drawing profile (conformance level C1), so it
runs on every backend of NewGUI.

**Typical operating system:** Linux distributions with KDE Plasma 4, such as
Kubuntu, openSUSE and Fedora KDE.

![NewGUI's gallery in the look Oxygen, light: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-oxygen-light.png)

![The same gallery in the dark variant](../images/gallery-oxygen-dark.png)

The values below were measured in Fedora 43 with Oxygen and KWin 6.7.6 and Qt
6.10.3, from the rendered pixels of Qt's widgets and of the decoration, with the
color schemes Oxygen and Oxygen Dark. The code is written from these numbers. It
contains no code, image or icon of Oxygen or of KWin, which are under the GPL
and the LGPL.

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `liboxygenlook_plugin`,
the file `ngui-look-oxygen.so` and the look `oxygen`.

## Surfaces {#surfaces}

Oxygen has no borders. What can be pressed stands out: a surface with a gradient
and a line of light just inside its edge, and a shadow around it, for which the
control keeps 3 pixels free on every side. What takes something in is sunk: a
black shade along the inside of its edges, darkest at the top, and a line of
light below it. A button that is pressed or on is sunk too.

Under the mouse and with the keyboard focus a glow takes the place of the
shadow, 90 %, 36 % and 9 % of its color in the three pixels. In what is sunk the
glow goes inwards: 98 %, 54 %, 22 % and 3 %.

| Shade, black | Top, below it | Sides, beside them | Bottom |
| --- | --- | --- | --- |
| Shadow of a button, light: outwards from its edge | 6 % | 20 %, 3 % | 39 %, 16 %, 2 % |
| Text field, frame, pressed flat button | 33 %, 13.5 % | 16 %, 3 % | 5 % |
| Progress bar, scroll bar | 33 %, 16 % | 15 %, 4 % | 5 % |
| Groove of a slider | 23 %, 12 % | 9 %, 2 % | 3 % |
| Pressed button, light | 39 %, 13.7 % | 23.5 %, 3.5 % | 11.5 % |
| Pressed button, dark | 54 %, 13 % | 45 %, 5 % | 39 % |

The light variant has a blue accent, the dark one an orange one. With another
accent the look makes the same step from that one, in lightness and saturation
(HSL), so that they stay together:

| Part | Light | Dark |
| --- | --- | --- |
| Accent: selected text, line around a selected row | `#43ACE8` | `#F79F52` |
| Selected row | `#75CCFD` to `#46AEEA` | `#FEC592` to `#F8A256` |
| Selected row under the mouse | `#91D7FF` to `#4FBFFF`, line `#4ABDFF` | `#FFD3AD` to `#FFB06A`, line `#FFAD65` |
| Row under the mouse | `#E3F5FF` to `#DAEFFB`, line `#BBE1F7` | `#4B3E34` to `#4A3728`, line `#6B4D31` |
| Glow under the mouse, with the focus | `#6ED6FF`, `#3AA7DD` | `#FFE5D0`, `#F0D5C2` |
| Progress bar | `#99CDF1`, `#59ACDB`, `#9DCFF2` | `#C79C7D`, `#CC8548`, `#C69E82` |
| Its line at the sides, above, below | `#43ABE7`, `#C0E1F9`, `#3890C2` | `#F69E51`, `#CBA690`, `#D1833A` |
| Link | `#0057AE` | `#58ACFF` |

Text on the accent is white in the light variant and dark in the dark one; on
another accent the other of the two where that could not be read.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Window, its text | `#D6D2D0`, `#221F1E` | `#262423`, `#FFE8DF` |
| Disabled text, on a button | `#908C8B`, `#969390` | `#6D6460`, `#786F6A` |
| Button | `#F7F7F6` to `#E9E7E5` | `#554F4B` to `#423D3A` |
| Its line of light: above, at the sides, below | `#FCFCFC`, `#FAF9F9`, `#ECEBEB` | `#5C5550`, `#59544F`, `#524D48` |
| Disabled button | `#F4F3F2` to `#DFDCD9` | `#534D49` to `#3F3B37` |
| Default button | `#FAF9F9` to `#F0EEED` | `#5D5752` to `#4A4541` |
| Button pressed, on | `#F2F0EF` to `#EAE8E6`, `#EFEEEC` to `#E6E4E1` | `#4E4844` to `#433E3B`, `#4A4541` to `#403B38` |
| Bottom of a groove, of a flat button that is on | `#B2AAA6` | `#211F1E` |
| Light below what is sunk, below arrows and signs | `#E9E6E5`, `#FCFBFB` | `#3A3735`, `#524C48` |
| Text field and list, disabled | `#FFFFFF`, `#F3F3F3` | `#1E1D1D`, `#1D1C1C` |
| Text in them | `#1F1C1B` | `#FFE6DE` |
| Check box | `#F1EFEE` to `#E9E7E5` | `#4C4743` to `#433E3A` |
| Radio button | `#DDDAD7` to `#D1CDC8` | `#443F3B` to `#393532` |
| Thumb of a slider | `#F8F7F7` to `#D3CFCC` | `#5D5751` to `#45403C` |
| Thumb of a scroll bar | `#E0DDDA` to `#CEC9C4` | `#3B3735` to `#36322F` |
| Selected tab, the others, the line between them | `#E9E7E6` to `#D6D2D0`, `#CAC5C3`, `#BCB5B2` | `#383533` to `#262423`, `#282624`, `#292826` |
| Light around the page of a tab view: above, sides, below | `#F6F5F5`, `#F5F4F4`, `#E7E6E6` | `#43403E`, `#423F3D`, `#403C3A` |
| Below column titles, three rows; the dots between them | `#E9E7E6`, `#D8D4D2`, `#C5BFBC`; `#8C8784` | `#383533`, `#353231`, `#242221`; `#151413` |
| Separator | `#C4BEBB` | `#353231` |
| Menu | `#E1DFDD` to `#C1BBB8` | `#33302F` to `#232120` |
| Its line of light: above, at the sides | `#F9F9F8`, `#EDEBEA` | `#4D4946`, `#413D3A` |
| Selected item of a menu, open title of a menu bar | `#C6C0BD`, `#B1A9A6` | `#262423`, `#201F1E` |
| Title bar, from its sides to its middle | `#E1DEDD` to `#F8F7F7` | `#32302E` to `#484442` |
| The same without the focus | `#E3DEDB` to `#F8F6F6` | `#342F2D` to `#49433F` |
| Title button | `#EFEEEC` to `#C5C1BD` | `#504A46` to `#3A3633` |
| Close button under the mouse | `#BF0303` | `#BF0303` |
| Tool tip | `#181513`, `#E7FDFF` | `#181513`, `#FFF2E4` |
| Success, failure | `#006E28`, `#BF0303` | `#3FA35E`, `#E25A50` |

## Sizes {#sizes}

In pixels at 10 pt (13.3 pixels). Sizes of controls follow the font in use,
rounded to whole pixels; lines, radii and bars do not. They include the 3 pixels
of room for shadow and glow on each side.

| Part | Size |
| --- | --- |
| Corners of buttons, fields, grooves and pages | radius 3.5 |
| Corners of rows, of a menu | radius 2.5, radius 4 |
| Button and drop-down, text field | 34 high, 32 high |
| Check box and radio button | 23, their surfaces 17 and 15 |
| Slider | groove 5, thumb 21 |
| Switch | 42 × 21 |
| Progress bar | 24 and the line of light |
| Bar of a tab view | 36 with the first row of the page; tabs that are not selected begin 1 lower |
| Item of a menu | 29 |
| Column title | 30 |
| Scroll bar | 17, its groove 13, its thumb 9 |
| Title bar | 32, buttons of 14, 28 apart |

A window has round corners at the top and no line around it. The active one has
a blue glow instead of a shadow, from `#60C6F6` at 69 % to `#54A7F0`, 31 pixels
wide; the others a black shadow of 60 % at the edge, 37 wide and a pixel lower
than the window. The look draws both pixel by pixel from the measured opacities.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings, as the style does; it was measured with Noto Sans of 10 pt. How a
program or the user switches this is described for
[the Adwaita look](adwaita-look.md#fonts). No label is bold.

## Differences from the theme {#differences}

- **Background of the window.** The theme can lay a light gradient over the
  window's upper part. It was measured without it, and the look leaves it out:
  NewGUI gives a window one color.
- **Links, success and failure** in the dark variant are lighter than in its
  color scheme, where they could hardly be read on the dark window. The link's
  color is the one the scheme has on tool tips.
- **Switches** do not exist in Qt's widgets. The look makes them from the
  theme's parts: a groove, filled with the accent when on, and the thumb of a
  slider.
- **Groups** have the theme's outline, which vanishes downwards, but not the
  slightly lighter surface in it, since views in the group have the window's
  color. The title stands in the outline, where NewGUI has it, not below it.
- **Progress bar.** The theme's glow around the middle is drawn as a gradient
  from top to bottom.
- **Separators** are one line of the same strength; the theme's have a line of
  light below them, and both vanish towards their ends.
- **Lists with the focus** have the first of the glow's four lines, and square
  corners: the rest would lie on the rows.
- **Scroll bars** have one button at each end, the theme two at the lower one.
- **Buttons of a spinner** are NewGUI's plus and minus side by side, not the
  theme's two arrows above each other. Their glow lies around the sign, whose
  color NewGUI chooses.
- **Text of a drop-down** stands a pixel and a half above the middle: NewGUI
  places it as in Haiku's menu bar.
- **Invalid text field** has a red glow and a reddish surface. The theme does
  not mark it.
- **Shadow of menus** is the one of a window without the focus: this is an
  assumption, since the theme's menus could not be measured with theirs.
- **Glow around the active window** keeps its blue with another accent, as in
  KWin, where it has a color of its own.
- **Radio items of a menu** have a check mark: NewGUI does not tell the look
  which of the two an item is.
- **Animations.** The theme fades its glow in and out. Changes of state are
  immediate, as in every look.

## Measuring again {#measuring}

The look was measured with the tool for KDE's styles that
[the look Breeze](breeze-look.md#measuring) describes. For Oxygen:

```sh
docker build --build-arg UID="$(id -u)" -t kde-measure libbreezelook/tools/measure
libbreezelook/tools/measure/run.sh build/measure oxygen     # light.txt, dark.txt, *.png
```
