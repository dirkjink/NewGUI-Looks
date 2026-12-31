# The look UKUI

`libukuilook` draws NewGUI's controls as UKUI's theme for Qt 6 draws its own, and
its window frames as UKUI's Wayland compositor draws them: the look of the
desktop of Ubuntu Kylin and openKylin, light and dark. Its ID is `ukui`, its
display name "UKUI". It needs only the core drawing profile (conformance level
C1), so it runs on every backend of NewGUI.

**Typical operating system:** Ubuntu Kylin and openKylin.

![NewGUI's gallery in the look UKUI: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-ukui-light.png)

The values below were measured with qt6-ukui-platformtheme 4.20.1.1, ukui-themes
4.0.0.0 and kylin-wayland-compositor 1.3.1.1, as Ubuntu 26.04 has them, from the
rendered pixels of Qt's widgets and of a window on the screen. The code is
written from these numbers. It contains no code, image or icon of the theme,
which is under the GPL and the LGPL, or of the compositor, which is under the MIT
license and in parts under the LGPL.

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libukuilook_plugin`,
the file `ngui-look-ukui.so` and the look `ukui`.

## Surfaces {#surfaces}

Everything is flat and nearly nothing has a border. The theme gets its grays by
laying a veil over what is below, black in the light variant and white in the
dark one:

| Strength | Where |
| --- | --- |
| 5 % | list row under the mouse |
| 7.7 % | disabled button, check box, switch |
| 10 % | button at rest, groove of a slider, trough of a progress bar, thumb of a scroll bar |
| 15 % | the same under the mouse, selected item of a menu |
| 20 % | button pressed, selected row of a list |

The accent gets the same veil: 5 % under the mouse, 20 % while it is held. What
is disabled keeps 45 % of the accent. This was measured with a blue, an orange
and a green accent and holds within three steps of 255.

The default button is in the accent. In Qt's widgets the theme leaves it gray and
draws a button in the accent only when the application marks it as important,
which UKUI's own dialogs do; NewGUI's default button stands for that one.

Text on the accent is white, and dark on a pale accent, on which white could not
be read.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Window, text | `#F6F6F6`, `#252525` | `#2E2E2E`, `#EAEAEA` |
| Disabled text | `#969696` | `#767676` |
| Button | `#DDDDDD` | `#434343` |
| Button under the mouse, pressed | `#D1D1D1`, `#C5C5C5` | `#4D4D4D`, `#585858` |
| Button disabled | `#E3E3E3` | `#3E3E3E` |
| Text field, under the mouse | `#E6E6E6`, `#DCDCDC` | `#4A4A4A`, `#545454` |
| Text field with the focus, disabled | `#FFFFFF`, `#EEEEEE` | `#1E1E1E`, `#3C3C3C` |
| List, page of a tab view, group, menu | `#FFFFFF` | `#1E1E1E` |
| Selected row, row under the mouse | `#CCCCCC`, `#F2F2F2` | `#4B4B4B`, `#292929` |
| Selected item of a menu | `#D9D9D9` | `#404040` |
| Thumb of a scroll bar, under the mouse | `#E5E5E5`, `#D9D9D9` | `#353535`, `#404040` |
| Lines | `#E6E6E6` | `#414141` |
| Title bar, without the focus | `#FFFFFF`, `#FAFAFA` | `#1E1E1E`, `#222222` |
| Title and symbols, without the focus | `#262626`, `#A3A3A3` | `#E9E9E9`, `#646464` |
| Title button under the mouse, close | `#D9D9D9`, `#E93C3C` | `#404040`, `#E93C3C` |
| Tool tip | `#FFFFFF` | `#1E1E1E` |

The accent is UKUI's blue, `#3790FA` in both variants, or any color the
application or the system names. Links are in the accent, visited ones in the
accent under 20 % black.

## Sizes {#sizes}

In pixels at 10 pt (13.3 pixels). Sizes of controls follow the font in use,
rounded to whole pixels; lines, radii and bars do not.

| Part | Size |
| --- | --- |
| Corners of buttons, fields, groups and selections | radius 6 |
| Corners of menus and of the selected tab | radius 8 |
| Button, drop-down, text field | 36 high |
| Check box, radio button | 16 |
| Switch | 44 × 22, thumb 16 |
| Slider | groove 4, thumb 18 with a ring of 4 |
| Progress bar | 18 |
| Bar of a tab view | 40 |
| Menu | items 36 high, the selection 4 from the menu's edges |
| Column title | 36 |
| Scroll bar | 16, thumb 4, under the mouse 8, in the middle |
| Title bar | 38 high, buttons 30 × 30 and 2 apart |

A text field with the focus has a ring in the accent, 2 wide, at the inside of
its edge.

A window has round corners of 12 on all sides and a line around it at 10 %, black
in the light variant and white in the dark one. Its shadow is black and differs
by the variant:

| Shadow | Down | Blur | Spread | Opacity |
| --- | --- | --- | --- | --- |
| Light | 22 | 34 | 0 | 31.5 % |
| Light, without the focus | 15 | 22 | 0 | 21.4 % |
| Dark | 30 | 86 | -1 | 41.5 % |
| Dark, without the focus | 25 | 70 | 6 | 25.2 % |

These were fitted to the measured pixels on all four sides and stay within 1.1 %
of them.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings, as the theme does; it was measured with Noto Sans of 10 pt. How a
program or the user switches this is described for
[the Adwaita look](adwaita-look.md#fonts). Nothing is bold.

## Differences from the theme {#differences}

- **Focus.** The theme shows it only in text fields. A look must show it
  everywhere: buttons and drop-downs have the text field's ring, the ones in the
  accent one in the text's color; check boxes, radio buttons and switches have
  it around them, and the middle of a slider's thumb becomes smaller. A list
  has a line in the accent.
- **Outline of a menu.** Only the menu's inside was measured. Its line and its
  shadow are those of a window without the focus.
- **Pressed title buttons.** They could not be measured, since the compositor
  acts at once when the mouse goes down. They have the veil of a pressed button.
- **Icon in the title bar.** The theme puts the application's icon before the
  title; NewGUI gives none to the frame, so that the title begins at the left.
- **Buttons that stay on.** NewGUI does not tell the look whether a button is
  held or stays on. Under the mouse it is drawn as held, otherwise as on, in the
  accent.
- **Spinner.** Its buttons are side by side with a plus and a minus sign; the
  theme has two arrows, one above the other. The field is as gray as other
  fields, the theme's as a button.
- **Text of a drop-down** stands two pixels above the middle: NewGUI places it
  with the margins of a menu that has no look yet.
- **Rows of lists and trees** are as high as NewGUI makes them; the theme's have
  36 pixels. Its dotted lines between the rows of a tree are missing.
- **Check box** is 16 wide, a pixel wider than the theme's, so that its edges lie
  on whole pixels.
- **An invalid text field** has a ring in the red of the close button; the theme
  has no such state.
- **Success** has NewGUI's green: the theme has no color for it.
- **Animations.** Changes of state are immediate, as in every look.

## Measuring again {#measuring}

`libukuilook/tools/measure/` holds what the values were measured with: a
container with the packages of a fixed day, a program that shows every control in
every state, the switches of UKUI's Qt Quick style, and scripts that take
pictures of a window under UKUI's compositor, all without a screen. For the round
corners and the shadow the compositor needs a graphics card's render node
(`/dev/dri/renderD128`). They write sizes, colors and pictures:

```sh
docker build --build-arg UID="$(id -u)" -t ukui-measure libukuilook/tools/measure
libukuilook/tools/measure/run.sh build/measure              # *.txt, *.png
libukuilook/tools/measure/run.sh build/orange '#F37329'     # another accent
```

For a newer UKUI, change the day and the base image in the `Dockerfile` and
compare the text files.
