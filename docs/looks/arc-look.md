# The look Arc

`libarclook` draws NewGUI's controls as the theme Arc draws those of GTK 3, and
its window frames as the window manager Marco draws them with that theme: flat,
light or dark. Arc belongs to no desktop; many distributions offer it. Its ID is
`arc`, its display name "Arc". It needs only the core drawing profile
(conformance level C1), so it runs on every backend of NewGUI.

**Typical operating system:** Ubuntu Budgie, in a variant of its own; otherwise
a theme to install on any Linux.

![NewGUI's gallery in the look Arc: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-arc-light.png)

The values below were measured in Ubuntu 24.04 with Arc 20221218 (its variants
`Arc` and `Arc-Dark`), GTK 3.24.41 and Marco 1.26.2, from the rendered pixels of
GTK's widgets and of Marco's window frame. The code is written from these
numbers. It contains no code, image or icon of Arc or of Marco, which are under
the GPL.

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libarclook_plugin`, the
file `ngui-look-arc.so` and the look `arc`.

## Surfaces {#surfaces}

Every surface has one color, and nothing but menus and windows throws a shadow.
What is on or pressed has the accent as its surface. In the light variant it has
no border then; the dark one keeps its nearly black border. The signs of check
boxes, radio buttons and switches and the thumb of a switch look cut out of the
accent: they have the color of an empty check box, white in the light and dark
in the dark variant.

Text and signs on the accent change to white or dark where the theme's color
could not be read on an accent the user chose.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Window, text | `#F5F6F7`, `#5C616C` | `#383C4A`, `#D3DAE3` |
| Border of controls | `#CFD6E6` | `#2B2E39` |
| Border of pages, groups, lists and menus | `#DCDFE3` | `#2B2E39` |
| Button, under the mouse | `#FBFBFC`, `#FFFFFF` | `#444A58`, `#505666` |
| Button disabled, border, text | `#F8F9FA`, `#E0E5ED`, `#A1A4AB` | `#3E4351`, `#303440`, `#7E838F` |
| Button on and disabled, border | the accent at 45 %, at 56 % | the accent at 45 % |
| Text field, disabled | `#FFFFFF`, `#FAFBFB` | `#404552`, `#3C414E` |
| Empty check box, border | `#FFFFFF`, `#CFD6E6` | `#2D323D`, `#262A35` |
| Switch that is off, thumb | `#CFD6E6`, `#FFFFFF` | `#5B627B`, `#353A47` |
| Slider and progress bar, not filled | `#CFD6E6` | `#2D303B` |
| Thumb of a slider, border | `#FBFBFC`, `#B7C2D8` | `#444A58`, `#262933` |
| List and page of a tab view | `#FFFFFF` | `#404552` |
| Sidebar | `#FBFBFC` | `#3C4150` |
| Column title, line between two | `#7D8189`, `#DADBDC` | `#B6BCC6`, `#4E515E` |
| Tab under the mouse | `#FAFBFB` | `#3C404E` |
| Menu | `#FFFFFF` | `#383C4A` |
| Menu bar, title bar | `#E7E8EB` | `#2F343F` |
| Title bar, its first row | `#EFF0F2` | `#363B48` |
| Title, without the focus | `#6F788D`, `#9CA2B0` | `#AFB9C6`, `#7E8792` |
| Close, under the mouse, pressed | `#F46067`, `#F68086`, `#F13039` | `#CC575D`, `#D7787D`, `#BE3841` |
| Scroll bar, thumb, under the mouse | `#FCFCFC`, `#B8BABF`, `#C7C9CD` | `#3E434F`, `#767B87`, `#676B78` |
| Tool tip, text | `#535969`, `#BAC3CF` | `#4A5060`, `#BAC3CF` |
| Link | `#2679DB` | `#A9CAF1` |
| Success, failure | `#4E9A06`, `#FC4138` | `#73D216`, `#FC4138` |

The accent is Arc's blue, `#5294E2` in both variants, or any color the
application or the system names. A link is the accent with 83 %, in the dark
variant 133 % of its lightness.

## Sizes {#sizes}

In pixels at 10 pt (13.3 pixels). Sizes of controls follow the font in use,
rounded to whole pixels; lines, radii and bars do not.

| Part | Size |
| --- | --- |
| Corners of buttons, fields and tabs | radius 3 |
| Button, drop-down, text field | 28 high |
| Check box, radio button | 14, with a pixel around it |
| Switch | 50 × 20, thumb 18 |
| Slider | groove 5, thumb 17 |
| Progress bar | 6 |
| Bar of a tab view | 25, the selected tab open to its page |
| Menu | square corners, items 29 high, selection from side to side |
| Column title | 25 |
| Scroll bar | 13 with the line at its side, thumb 6 |
| Title bar | 28 high, the middles of its buttons 30 apart, the last 17 from the edge |

The focus is a dashed line, two pixels on and one off, in the text's color at
30 %: inside a button, around a check box, around the thumb of a switch. A text
field has a border in the accent instead, in the dark variant a line in the
accent inside its border.

A window has round corners at the top and, in the dark variant, a line around
it. Its shadow is black at 17 %, 14 wide and 6 wider than the window, without
the focus at 19 %, 13 wide and 4 wider; it lies evenly on all sides. The shadow
of a menu is black at 9 %, 12 wide and 4 lower, in the dark variant at 39 %, 10
wide and 3 lower. The shadows were fitted to the measured pixels.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings, as the theme does; it was measured with Noto Sans of 10 pt. How a
program or the user switches this is described for
[the Adwaita look](adwaita-look.md#fonts). Column titles and the title of a
window are bold.

## Differences from the theme {#differences}

- **Default button** has the accent, lighter under the mouse and darker while it
  is pressed. The theme does not mark it. It has a color for the action it
  suggests, a cyan that does not follow the accent; the two changes are that
  color's.
- **Text of tabs.** The titles of tabs that are not selected have the usual text
  color; the theme shows them paler.
- **Text of a menu bar** has the color of other text; the theme's is a little
  bluer and paler, `#6F788D` and `#AFB9C6`.
- **Focus of a slider** is the accent as the border of its thumb. A list with
  the focus has a border in the accent.
- **Pressed button of a spinner** is tinted with the accent, so that a click
  shows.
- **Invalid text field** has a red border and a surface with a fifth of that red.
  The theme fills the field with a strong red and writes in white, but NewGUI
  keeps the color of the text.
- **Title bar of the dark variant** is as high as the light one's; the theme's is
  a pixel higher, and its buttons are two pixels nearer to the edge.
- **Success in the light variant** is a darker green. The theme's, `#73D216`, can
  hardly be read on its window.
- **Radio items of a menu** have the box of a check mark: NewGUI does not tell
  the look which of the two an item is.
- **Tool bars** have the window's color; the theme gives them the one of the
  menu bar, but NewGUI has no color for them.
- **Scroll bar.** With nothing to scroll there is no trough: the theme hides the
  bar, NewGUI leaves its place empty.
- **Animations.** Changes of state are immediate, as in every look.

## Measuring again {#measuring}

The look was measured with the tool for themes of GTK 3 that
[the look Menta](menta-look.md#measuring) describes. For Arc:

```sh
docker build --build-arg UID="$(id -u)" -t gtk3-measure libmentalook/tools/gtk3
libmentalook/tools/gtk3/run.sh build/measure Arc=Adwaita Arc-Dark=Adwaita
```
