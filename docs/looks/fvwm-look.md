# The look fvwm

`libfvwmlook` is the look of OpenBSD's X11: the window frames of the window
manager fvwm, in the colors OpenBSD gives them, around the controls of
[the look Athena](athena-look.md). OpenBSD has no controls of its own; the
programs that come with its X11 are drawn by the Athena widgets. Its ID is
`fvwm`, its display name "fvwm". It needs only the core drawing profile
(conformance level C1), so it runs on every backend of NewGUI.

**Typical operating system:** OpenBSD, which comes with fvwm and this
configuration.

![NewGUI's gallery in the look fvwm: a file browser, black on white, in a blue raised window frame](../images/gallery-fvwm-light.png)

The values below were measured in OpenBSD 8.0 in a virtual machine, from the
rendered pixels of its fvwm 2.2.5 with the configuration it comes with. In the
sizes of the original, the frame the look draws is the same pixel by pixel, but
for the title's text. The code is written from these numbers and contains no
code, image or font of fvwm.

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libfvwmlook_plugin`,
the file `ngui-look-fvwm.so` and the look `fvwm`.

## Controls {#controls}

They are those of [the look Athena](athena-look.md#two-colors), in both variants:
black on white, and white on black. The library uses `libathenalook`; a shared
one must be installed beside it, also for the plugin. The Athena widgets were
compared too: OpenBSD draws them exactly as Ubuntu, where that look was measured.

## Window frame {#frame}

The frame is put together from raised parts of one color: four corners, four
edges, the title and the buttons. Each has two light lines above and at the left
and two dark ones below and at the right, which meet on the diagonal. Outside and
around the content lies one dark line. What is pressed has light and dark
exchanged; the signs stay as they are.

| Part | Size |
| --- | --- |
| Edge | 7: a dark line, two light ones, two of the surface, two dark ones |
| Corner | as long as the edge and the title, to the end of the button beside it |
| Title | 22 high, the text in the middle, bold |
| Buttons | 22 × 22, side by side |
| Signs, raised by one line | 12 × 6 for the window's menu, 6 × 6 to minimize, 12 × 12 to maximize |

fvwm opens the window's menu with the button at the left, and a double click on
it closes. Here a click closes. The frame resizes the window; a corner moves two
edges.

## Colors {#colors}

| Part | Surface | Light | Dark |
| --- | --- | --- | --- |
| Active window | `#0000FF` | `#6666FF` | `#1F1F5F` |
| Other windows | `#8B0000` | `#C30000` | `#341111` |
| Title | `#BEBEBE` | | |

The accent of the system takes the place of the blue. The light lines have 1.4
times the lightness and saturation (HLS) of the surface, at most 1, the dark ones
half of both. That meets the lines of all ten colors measured, to 1.6 of 255. On a
bright accent the title is black.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings. fvwm uses the bitmap font Times bold of 14 pixels for titles. How a
program or the user switches this is described for
[the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

The controls differ from the Athena widgets as
[the look Athena](athena-look.md#differences) does. The frame:

- **Button at the left** closes the window. fvwm opens the window's menu with it,
  and closes only at a double click: NewGUI has no button for that menu.
- **Dialogs** have the buttons the window's flags allow. In fvwm they have only the
  one at the left.
- **Title** is 22 high, a line of the font and four pixels; the measured one is
  19, with signs of 11 and 5 pixels.
- **Dark variant** changes the controls only: the frame has one set of colors.
- **Windows that cannot be resized** have a frame without gaps at the corners, so
  that one sees it. fvwm was not measured with one.
- **Pressed title bar and edges** stay raised: NewGUI tells the look only of
  pressed buttons.
- **Title on a bright accent** is black, so that it can be read; fvwm has one gray
  for all titles.
- **Fonts** are those of the desktop, not the bitmap font Times.
- **Menus** are those of the Athena widgets. fvwm's own, gray and raised, belong
  to the window manager, not to programs.
- **Terminals** have a small picture in place of the bar on their left button in
  OpenBSD; the look does not know the program.

## Measuring again {#measuring}

`libfvwmlook/tools/measure/` holds what the values were measured with: a container
with QEMU and the files of OpenBSD 8.0, checked against its checksums, and the
scripts that install it without a question, start fvwm on a screen without a
monitor, and write pictures and the colors in them. It needs `/dev/kvm`:

```sh
cd libfvwmlook/tools/measure
docker build -t fvwm-measure .
./run.sh ~/measure > ~/measure.txt     # needs Python with Pillow
```

The first run takes about three minutes, later ones one. For a newer version,
change `OPENBSD` in the `Dockerfile`, take the lines of `SHA256` from the
release's own file, change the `80` in the names of the sets in `install.conf` and
`vm.py`, and compare the text files.
