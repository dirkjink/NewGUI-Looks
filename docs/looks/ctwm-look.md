# The look ctwm

`libctwmlook` is the look of NetBSD's X11: the window frames of the window
manager ctwm, in the colors NetBSD gives them, around the controls of
[the look Athena](athena-look.md). NetBSD has no controls of its own; the
programs that come with its X11 are drawn by the Athena widgets. Its ID is
`ctwm`, its display name "ctwm". It needs only the core drawing profile
(conformance level C1), so it runs on every backend of NewGUI.

**Typical operating system:** NetBSD, whose X11 starts ctwm with this
configuration unless the user chooses another window manager.

![NewGUI's gallery in the look ctwm: a file browser, black on white, with a lavender title bar and a thin red edge](../images/gallery-ctwm-light.png)

The values below were measured in NetBSD 11.1 in a virtual machine, from the
rendered pixels of its ctwm 4.1.0 with the configuration it comes with. In the
sizes of the original, the frame the look draws is the same pixel by pixel, but
for the title's text and the signs on the buttons, which are drawn anew. The code
is written from these numbers and contains no code, image or font of ctwm.

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libctwmlook_plugin`,
the file `ngui-look-ctwm.so` and the look `ctwm`.

## Controls {#controls}

They are those of [the look Athena](athena-look.md#two-colors), in both variants:
black on white, and white on black. The library uses `libathenalook`; a shared
one must be installed beside it, also for the plugin. The Athena widgets were
compared too: NetBSD draws them exactly as Ubuntu, where that look was measured.

## Window frame {#frame}

A thin raised edge lies around the title bar and the content: one light line and
two dark ones, on each of the four sides. Gaps of a pixel part it into four corners
and four sides; the arms of the corners at the right and below have two light
lines and one dark one. The title bar is made of parts beside each other, each
with a light line above and at the left and a dark one below and at the right.

| Part | Size |
| --- | --- |
| Edge | 3: a light line, two dark ones |
| Corner | as long as the edge and the title bar, to the end of the button beside it |
| Title | 22 high, the text at the left, 3 from the button, bold |
| Buttons | 22 × 22, side by side |
| Signs | a triangle of 6 for the window's menu, a small square in a large one of 14 to maximize, a cross of 11 to close |

In ctwm the button at the left opens the window's menu, whose first entry
iconifies the window; here a click minimizes. The one with the squares begins to
resize the window; here it maximizes. The edge resizes, as in ctwm; a corner moves
two sides.

## Colors {#colors}

| Part | Color | Light | Dark |
| --- | --- | --- | --- |
| Edge of the active window | `#B22222` | `#D17A7A` | `#470D0D` |
| Edge of the other windows | `#4682B4` | `#90B4D2` | `#1C3448` |
| Title bar, of every window | `#E6E6FA` | `#F0F0FC` | `#5C5C64` |
| Title | `#000000` | | |

The accent of the system takes the place of the red. The light lines are two
fifths of the way from the color to white, the dark ones two fifths of the color.
That meets the lines of all eleven colors measured, to one of 255. The edge
consists of the lines only: its color itself is seen nowhere.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings. NetBSD uses the bitmap font Spleen of 16 pixels for titles, of another
size on small and large screens. How a program or the user switches this is
described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

The controls differ from the Athena widgets as
[the look Athena](athena-look.md#differences) does. The frame:

- **Title bar** is 22 high, a line of the font and four pixels; the measured one
  is 19.
- **Buttons** minimize and maximize where those of ctwm open the window's menu and
  resize: NewGUI has no such buttons.
- **Signs on the buttons** are drawn anew, not copied from ctwm's pictures.
- **Pressed buttons** are sunken; those of ctwm do not change.
- **Dark variant** changes the controls only: the frame has one set of colors.
- **Windows that cannot be resized** have an edge without gaps at the corners, so
  that one sees it. ctwm was not measured with one.
- **Edge** is 3 wide on every screen; NetBSD's configuration has 1 on small
  screens and up to 12 on large ones. NewGUI's scale does that here.
- **Fonts** are those of the desktop, not the bitmap font Spleen.
- **Menus** are those of the Athena widgets. ctwm's own, with an orange title,
  belong to the window manager, not to programs; so do its list of windows and its
  map of workspaces.

## Measuring again {#measuring}

`libctwmlook/tools/measure/` holds what the values were measured with: a container
with QEMU and the live image of NetBSD 11.1, checked against its checksum, and the
scripts that start ctwm in it on a screen without a monitor, and write pictures and
the colors in them. It needs `/dev/kvm`:

```sh
cd libctwmlook/tools/measure
docker build -t ctwm-measure .
./run.sh ~/measure > ~/measure.txt     # needs Python with Pillow
```

A run takes less than a minute; nothing is installed. For a newer version, change
`NETBSD` in the `Dockerfile`, take the line of `SHA512` from the release's own
file, and compare the text files.
