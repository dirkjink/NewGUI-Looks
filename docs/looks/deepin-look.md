# The look Deepin

`libdeepinlook` draws NewGUI's controls as Deepin's toolkit DTK draws its own,
and its window frames as Deepin's window manager draws them: the look of the
Deepin desktop, light and dark. Its ID is `deepin`, its display name "Deepin". It
needs only the core drawing profile (conformance level C1), so it runs on every
backend of NewGUI.

**Typical operating system:** deepin.

![NewGUI's gallery in the look Deepin: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-deepin-light.png)

The values below were measured with DTK 6.7.57 and deepin-kwin 6.1.72, as Arch
Linux packed them on 2026-12-27, from the rendered pixels of DTK's widgets and of
a window on the screen. The code is written from these numbers. It contains no
code, image or icon of DTK, which is under the LGPL, or of deepin-kwin, which is
under the GPL.

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libdeepinlook_plugin`,
the file `ngui-look-deepin.so` and the look `deepin`.

## Surfaces {#surfaces}

A button has a slight gradient from top to bottom and a border of its own color
under a veil: black at 5 %, in the dark variant white at 10 %. Fields, groups
and tabs are flat and have no border.

What is blue in the theme is the accent, made lighter by a part of the way to
white or darker by a part of the way to black. The look computes these tones, so
that they follow any accent:

| Part | Light | Dark |
| --- | --- | --- |
| Default button | 9 % lighter to the accent | the same |
| Default button under the mouse | 2 % to 10 % darker | 18 % to 10 % lighter |
| Default button pressed | 9 % to 14 % darker | 3 % to 11 % darker |
| Radio button under the mouse, pressed | 20 % lighter, 10 % darker | the same |
| Focus of a text field, open title of a menu bar | 10 % darker | the same |
| End of a progress bar | 30 % lighter | the same |

A pressed button is a bluish gray with the accent over it at 10 %, its label is
in the accent. This was measured with a blue, an orange and a green accent and
holds within one step of 255. What is disabled keeps 40 % of the accent, in the
dark variant 30 %.

Text on the accent is white, and dark on a pale accent, on which white could not
be read.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Window, text | `#F8F8F8`, `#4A4A4A` | `#252525`, `#BEBEBE` |
| Disabled text | `#959595` | `#7C7C7C` |
| Button | `#E6E6E6` to `#E3E3E3` | `#484848` to `#414141` |
| Button under the mouse | `#CFCFCF` to `#CCCCCC` | `#5A5A5A` to `#545454` |
| Button pressed | `#A0ADC8` to `#AAB6CE` | `#343B61` to `#313962` |
| Button disabled | `#F0F0F0` to `#EFEFEF` | `#2F2F2F` to `#2D2D2D` |
| Text field, disabled, invalid | `#E5E5E5`, `#F0F0F0`, `#F7DBDA` | `#444444`, `#2E2E2E`, `#432726` |
| Border of a check box, inside | `#696969`, `#F8F8F8` | `#A3A3A3` and `#7D7D7D`, `#121212` |
| Switch, its thumb when off | `#C6C6C6`, `#3C3C3C` | `#515151`, `#CACACA` |
| Groove of a slider | `#BFBFBF` | `#575757` |
| Trough of a progress bar | `#E0E0E0` | `#3A3A3A` |
| Group | `#F1F1F1` | `#2F2F2F` |
| Tab, line of its page | `#F0F0F0`, `#E3E3E3` | `#303030`, `#414141` |
| List, text | `#FFFFFF`, `#4D4D4D` | `#282828`, `#BFBFBF` |
| Column title, line below it | `#FFFFFF`, `#E5E5E5` | `#202020`, `#333333` |
| Thumb of a scroll bar, under the mouse | `#7C7C7C`, `#4B4B4B` | `#595959`, `#979797` |
| Menu, text | `#F8F8F8`, `#000000` | `#252525`, `#FFFFFF` |
| Title bar, without the focus | `#FFFFFF`, `#FCFCFC` | `#282828`, `#262626` |
| Title and symbols, without the focus | `#4D4D4D`, `#919191` | `#BEBEBE`, `#626262` |
| Title button under the mouse | `#E6E6E6` | `#3D3D3D` |
| Tool tip | `#FFFFFF` | `#2D2D2D` |
| Link | `#0082FA` | `#0082FA` |
| Failure | `#FF5736` | `#E43F2E` |

The accent is Deepin's blue, `#0081FF` in the light and `#024CCA` in the dark
variant, or any color the application or the system names.

## Sizes {#sizes}

In pixels at 10.5 pt (14 pixels). Sizes of controls follow the font in use,
rounded to whole pixels; lines, radii and bars do not.

| Part | Size |
| --- | --- |
| Corners of buttons, fields, tabs, groups and selections | radius 8 |
| Button, drop-down, text field | 36 high |
| Check box, radio button | 16 |
| Switch | 50 × 24, its thumb half of it |
| Slider | groove 4, of dashes 2 long and 1 apart; thumb 20 × 24 |
| Progress bar | 27 |
| Bar of a tab view | 36; tabs 34 high and 12 apart |
| Menu | items 27 high, the selection 6 from the menu's edges |
| Column title | 28 |
| Scroll bar | 16, thumb 6, under the mouse 8, 2 from the edge |
| Title bar | 50 high, buttons 50 × 50, symbols 12 wide |

The focus is a ring in the accent, 2 wide, at the inside of a control's edge,
with a gap of 1 to the surface. A check box, a radio button and a switch have
the ring around them, 2 away.

A window has round corners of 12 on all sides and, in the light variant, a line
around it in black at 10 %. Its shadow is black at 35 % and 32 wide, without the
focus at 15 % and 28; it reaches equally far at the sides and below, and 22 less
above. It was fitted to the measured pixels and stays within 1 % of them.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings, as the theme does; it was measured with Noto Sans of 10.5 pt. How a
program or the user switches this is described for
[the Adwaita look](adwaita-look.md#fonts). Nothing is bold.

## Differences from the theme {#differences}

- **Outline of a menu.** It could not be measured: in the container a menu is a
  square, translucent surface without a border and a shadow, since the effects
  of the desktop session are missing. The look gives it an opaque surface, the
  corners of its items, the theme's line for frames, and the shadow of a window
  without the focus.
- **Shadow of the title bar.** DTK shades the first 19 rows of the content below
  the title bar. The content belongs to the application, so the look leaves it
  out.
- **Menu button.** Deepin's title bars have a fourth button for the
  application's menu; NewGUI has none.
- **Buttons that stay on.** NewGUI does not tell the look whether a button is
  held or stays on. Under the mouse it is drawn as held, otherwise as on, in the
  accent.
- **Spinner.** Its buttons are flat ones inside the field, side by side; the
  theme has two buttons of their own beside it.
- **Thumb of a horizontal slider** is at most 19 high: NewGUI has no more room
  above the groove.
- **Text of a drop-down** stands a pixel above the middle: NewGUI places it as
  an item of a menu, whose items are lower than the button.
- **Arrow of a drop-down** has the text's color. The theme's stays black in the
  dark variant and can hardly be seen there.
- **Title of a group** stands above its surface; the theme puts it over the
  upper edge.
- **Focus of a list** is a line in the accent. The theme shows none.
- **Check mark.** The faint glow below a check box that is on is missing.
- **Links** follow an accent of the application or the system; the theme's keep
  their blue.
- **Success** has NewGUI's green: the theme has no color for it.
- **Radio items of a menu** have a check mark: NewGUI does not tell the look
  which of the two an item is.
- **Animations.** Changes of state are immediate, as in every look.

## Measuring again {#measuring}

`libdeepinlook/tools/measure/` holds what the values were measured with: a
container with the packages of a fixed day, a program that shows every control in
every state, and a script that takes pictures of a window under Deepin's window
manager, all without a screen. They write sizes, colors and pictures:

```sh
docker build --build-arg UID="$(id -u)" -t deepin-measure libdeepinlook/tools/measure
libdeepinlook/tools/measure/run.sh build/measure              # *.txt, *.png
libdeepinlook/tools/measure/run.sh build/orange '#F37329'     # another accent
```

For a newer DTK, change the day in the `Dockerfile` and compare the text files.
