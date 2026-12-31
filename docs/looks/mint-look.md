# The Mint-Y look

`libmintlook` draws NewGUI's controls and window frames as Linux Mint's theme
Mint-Y draws those of the Cinnamon desktop, light and dark. Its ID is `mint`,
its display name "Mint-Y". It needs only the core drawing profile (conformance
level C1), so it runs on every backend of NewGUI.

**Typical operating system:** Linux Mint.

![NewGUI's gallery in the look Mint-Y: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-mint-light.png)

The picture shows NewGUI's own font: pictures of the gallery are drawn without a
desktop, so there is no [font of its settings](#fonts) to take.

The values below were measured in Fedora 43 with Mint-Y 2.2.2, GTK 3.24.52 and
Muffin 6.4.1, from the rendered pixels of GTK's widgets and of Muffin's window
frame. The code is written from these numbers. It contains no code, image or
icon of Mint-Y, which is under the GPL.

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libmintlook_plugin`,
the file `ngui-look-mint.so` and the look `mint`.

## Surfaces {#surfaces}

Unlike the other themes, Mint-Y names most of its grays. Only these colors are
computed, so that they follow the palette and any accent:

| Part | Color |
| --- | --- |
| Dashed frame of the focus | the text color at 20 % |
| Disabled check box, radio button and switch | their colors at 55 % over the window |
| Filled part of a disabled slider | the accent at 55 % over its groove |
| Tool tip | the accent with 5 % of black, at 95 % |
| Close button under the mouse, pressed | the accent with 10 % of white, of black |

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Window, text | `#F5F5F5`, `#202020` | `#383838`, `#E5E5E5` |
| Lists, documents, text fields, page of a tab | `#FFFFFF` | `#404040` |
| Text in them | `#303030` | `#DADADA` |
| Border of buttons, groups, menus, tables and pages | `#C7C7C7` | `#292929` |
| Border of a text field | `#BABABA` | `#292929` |
| Button, under the mouse | `#FAFAFA`, `#FFFFFF` | `#454545`, `#525252` |
| Button pressed or on, border | `#D0D0D0`, `#AEAEAE` | `#303030`, `#0F0F0F` |
| Disabled button, border, text | `#F8F8F8`, `#DBDBDB`, `#8E8E8E` | `#3F3F3F`, `#2F2F2F`, `#8C8C8C` |
| Default button, under the mouse, pressed | `#6DB442`, `#88C663`, `#568F34` | the same |
| Check box, border, mark | `#FFFFFF`, `#CFCFCF`, `#FFFFFF` | `#2D2D2D`, `#262934`, `#2B303B` |
| Switch that is off, its thumb | `#CFCFCF`, `#FFFFFF` | `#5B5B5B`, `#353535` |
| Groove of a slider | `#C7C7C7` | `#2B2B2B` |
| Menu, selected item, separator | `#FFFFFF`, `#E6E6E6`, `#DFDFDF` | `#383838`, `#4C4C4C`, `#292929` |
| Title bar, its first row, menu bar | `#E8E8E8`, `#EEEEEE`, `#E8E8E8` | `#2B2B2B`, `#373737`, `#2B2B2B` |
| Open title of a menu bar | `#D1D1D1` | `#404040` |
| Column title, text | `#F2F2F2`, `#515151` | `#353535`, `#C0C0C0` |
| Sidebar, row under the mouse | `#FAFAFA`, `#F8F8F8` | `#3D3D3D`, `#494949` |
| Scroll bar, thumb, under the mouse | `#FCFCFC`, `#A7A7A7`, `#BABABA` | `#3D3D3D`, `#787878`, `#676767` |
| Field with an error, border | `#FD8D88`, `#FC4138` | `#B1413B`, `#FC4138` |
| Link | `#5294E2` | `#5294E2` |

The accent is Mint's aqua `#1F9EDE`, or any color the application or the system
names. Selected rows, marks that are on, filled bars, the border of a text
field with the focus, a pressed thumb and the disk of the close button are the
accent itself. The green of the default button stays with any accent.

## Sizes {#sizes}

In pixels at 10 pt (13.33 pixels). Sizes of controls follow the font in use,
rounded to whole pixels; lines, radii and bars do not.

| Part | Size |
| --- | --- |
| Corners of buttons and fields | radius 3 |
| Button | 34 high |
| Drop-down, text field | 31 high |
| Check box, radio button | 14 in a square of 16 |
| Switch | 52 × 24: the track 50 × 20, the thumb 18 |
| Slider | groove 5, thumb 17 |
| Progress bar | 8 |
| Tab | 24, and the line of its page |
| Menu | items 29 high, selection from side to side |
| Column title | 29 |
| Scroll bar | 13 with the line towards the content, thumb 6 |
| Arrow | 8 wide, 4 high, line 2 |
| Title bar | 32 high, buttons 18 wide, 28 apart: minimize, maximize, close |

The focus is a dashed line, two pixels and a gap of one, inside the border of a
button and around the label of a check box or radio button.

A window has a line of black at 23 %, dark at 75 %, around its edge, and round
corners at the top. Its shadow is black at 42 %, 18 wide, 2 larger and 3 lower
than the window; without the focus black at 26 %.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings, as the theme does: Ubuntu in a Linux Mint left as it is. The theme was
measured with Noto Sans of the same size. How a program or the user switches
this is described for [the Adwaita look](adwaita-look.md#fonts). Column titles
and the title of a window are bold.

## Differences from the theme {#differences}

- **Default button.** GTK's button that the Enter key presses looks like any
  other in Mint-Y. The look gives it the green the theme has for the suggested
  action of a dialog, which is what programs mean by it.
- **Text of tabs.** The titles of tabs that are not selected have the usual text
  color; the theme shows them at 42 %.
- **Spinner.** NewGUI draws minus and plus itself, with thinner lines.
- **Tool bars** have the window's color, not that of the menu bar: NewGUI has no
  surface of its own for them.
- **Focus.** The dashed frame of a check box surrounds its label only, not the
  box too. A switch and the thumb of a slider show the focus, which they do not
  in the theme.
- **Dark text field with the focus.** The accent takes the place of the border;
  the theme draws it inside the dark border.
- **Field with an error** has the red border in the dark variant too.
- **Animations.** Changes of state are immediate, as in every look.

## Measuring again {#measuring}

`libmintlook/tools/measure/` holds what the values were measured with: a
container with a fixed version of Fedora and two programs that show every
control in every state and the frame of a window, without a screen. They write
sizes, colors and pictures:

```sh
docker build --build-arg UID="$(id -u)" -t mint-measure libmintlook/tools/measure
libmintlook/tools/measure/run.sh build/measure     # *.txt, *.png
```

For a newer Mint-Y, change the version of Fedora in the `Dockerfile` and compare
the text files.
