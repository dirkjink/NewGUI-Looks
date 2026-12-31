# The look Sawfish

`libsawfishlook` draws NewGUI's controls and window frames after Sawfish, a
window manager for the X Window System, in its theme microGUI: title bars of
silver, a blue field behind the title that ends in three arcs, and round dark
buttons with yellow signs. Its ID is `sawfish`, its display name "Sawfish". It
needs only the core drawing profile (conformance level C1), so it runs on every
backend of NewGUI.

Sawfish 1.3 starts with the theme Crux in Debian 3.1; that has a look of its own
here, [The look Crux](crux-look.md). Of the other themes that come with it
microGUI is the one that resembles none of the looks here. It was made after the
desktop Photon of the operating system QNX.

**Typical operating system:** Linux and BSD with the window manager Sawfish, as
in GNOME 1.4 and before GNOME had one of its own. It was measured in Debian 3.1.

![NewGUI's gallery in the look Sawfish: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-sawfish-light.png)

The values below were measured in Debian 3.1, from the pixels of the theme's
window frames, at rest and pressed, with and without the focus. The code is
written from these numbers. It contains no code, image or font of Sawfish or
microGUI. The look is not made by those who made them, and differs from the
original [in many places](#differences).

A theme of Sawfish is only a window frame: programs bring their own controls and
menus, and Sawfish's own menus have those of GTK. All controls and menus are
**designed here**, from the surfaces, lines and signs of the frame.

How to see the look in NewGUI's gallery, and why icons of buttons can be missing
with a plugin, is the same as for [the Yaru look](yaru-look.md#gallery); the
target is `libsawfishlook_plugin`, the file `ngui-look-sawfish.so` and the look
`sawfish`.

## Surfaces {#surfaces}

There are three surfaces, those of the title bar. Each gets darker downwards, at
first slowly, then faster, and has a light line above and at the left.

| Surface | Light line | From | At 0.28 of its height | To, at 0.93 | Where |
| --- | --- | --- | --- | --- | --- |
| Silver | `#F4F4F4` | `#EAEAEA` | `#DADADA` | `#9D9D9D` | title bars; here also buttons, handles, menu bars, titles of columns, tabs |
| Blue | `#94ABD7` | `#6382C6` | `#577AB8` | `#376094` | behind the title of the active window; here also what is chosen or on, progress bars |
| Gray | `#B6B6B6` | `#949494` | `#888888` | `#6B6B6B` | behind the title of the other windows; here also grooves, scroll bars, what is on but disabled |

What is pressed is lit from below here: its surface is turned upside down, and
the line above it is dark. The theme does the same with the edge of a pressed
button. On upright scroll bars and sliders the surfaces get darker to the right.

A line, one pixel wide in `#333333`, goes around each control, as it goes around
the content of a window.

## Controls {#controls}

| State | A button |
| --- | --- |
| At rest, under the mouse | silver, with a black label |
| Disabled | the same, with a gray label |
| Pressed | silver lit from below; the label stays where it is |
| On | blue, with a white label |
| On, disabled | gray, with a light gray label |
| With the focus | a line inside the other one, blue on silver and white on blue |
| Default button | a line twice as wide |

Flat buttons, as in tool bars, show nothing of this until the mouse is over
them.

Check boxes and radio buttons are white fields. On they look like the buttons of
a window: dark, with a yellow cross or dot. Text fields and lists are white
boxes. With the focus a blue line lies inside a text field; that of a list is
blue itself. With nothing to scroll only the gray lane of a scroll bar is left.
Splitters are strips of silver between two lines, like the edge of a window.

Menus are flat and a little lighter than windows. The chosen item is blue; the
mark of an item is the cross in the color of its label.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows | `#DADADA` | `#2B2B2B` |
| Menus | `#EAEAEA` | `#363636` |
| Text on them and on silver | `#000000` | `#EAEAEA` |
| Disabled text | `#707070` | `#9A9A9A` |
| Lists, text fields, tool tips | `#FFFFFF` | `#1C1C1C` |
| Lines | `#333333` | `#101010` |
| Around groups | `#9D9D9D` | `#5A5A5A` |
| Silver, from and to | `#EAEAEA`, `#9D9D9D` | `#5A5A5A`, `#363636` |
| Gray, from and to | `#949494`, `#6B6B6B` | `#707070`, `#4E4E4E` |
| Blue in its middle | `#4E71AD` | `#4E71AD` |
| Line of the focus | `#4E71AD` | `#94ABD7` |
| Text on blue | `#FFFFFF` | `#FFFFFF` |
| Text on gray | `#D9D9D9` | `#D9D9D9` |
| Buttons of a window, marked check boxes | `#4A4A4A` | `#4A4A4A` |
| Signs on them | `#DCBE40` | `#DCBE40` |

The surfaces, the lines, the text on blue and gray and the signs are measured,
the other colors and all of the dark ones are chosen. The accent of the system
takes the place of the blue: the ends of its surface are as many steps lighter
and darker than it as measured. Text on a light one is black. The signs stay
yellow.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use,
rounded to whole pixels; lines, scroll bars and window frames do not.

| Part | Size | From |
| --- | --- | --- |
| Title bar | 19, with its three lines | measured |
| Edge of a window | 6, with its three lines | measured |
| Buttons of a window | 17 × 16, a disk of 9 in the middle | measured |
| Button, drop-down, text field | a line of the font, and 8 | chosen |
| Item of a menu | a line of the font, and 6; the label 18 from the left | chosen |
| Check box, radio button | 14; the cross 8 × 8, the dot 6 × 6 | chosen |
| Slider | the groove 6 high, the handle 11 × 18 | chosen |
| Switch | 36 × 16 | chosen |
| Progress bar | 14 high | chosen |
| Tab | a line of the font, and 6, above the line of the page | chosen |
| Titles of columns | 18 | chosen |
| Scroll bar | 16 | chosen |

## Window frame {#frame}

Two dark lines go around the window, `#4D4D4D` and `#333333`. Inside them the
edge has three rows of silver, `#F4F4F4`, `#DADADA` and `#AEAEAE`, always in
this order from the left to the right and downwards, and then a line around the
content.

The title begins at the left on its colored field, white with the focus and
light gray without it. Nine pixels after the title the field ends in arcs: two
silver bands and the silver of the bar, each two pixels from the next, bent to
the left. At the left side the field goes on beside the content for eight rows
and gets darker there.

At the right are three round buttons: the arrow down minimizes, the arrow up
maximizes, the cross closes. Each is a dark disk in a hollow with a yellow sign,
gray without the focus. The hollow is dark at the upper left and light at the
lower right, pressed the other way round. The mouse alone changes nothing.

The edges at the sides and below resize the window, 19 pixels at each end of
that below in both directions. A window that cannot be resized looks the same,
but has no button that maximizes. Windows without a title bar have the edge on
all four sides. There is no shadow around the window.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; labels and titles are plain. How a program or the user switches fonts
is described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **The theme:** only microGUI was measured. Sawfish comes with eight others and
  could load more; they look different.
- **Controls and menus**, as said above: none of them has a model in the theme.
- **The font:** the title is written in the font of the program, in the original
  in a sans-serif one of about this size. A title that is too long is cut in the
  original where its room ends; here it ends in an ellipsis.
- **The button at the left** of the title, which opens the menu of the window,
  is missing: NewGUI has no such button. The title begins where it was.
- **The hollow of a window's button** and its sign are drawn with circles and a
  pattern. They come close to the pixels of the original, but are not the same:
  of the edge of the hollow they are about ten steps of 255 off on average. The
  yellow is one color; the original has many shades of it.
- **A pressed button of a window without the focus** was not measured. It has the
  hollow of the others when pressed, and the gray sign.
- **The outermost line** is one color. At the left and below the original's is a
  little greener.
- **A window that cannot be resized** has no button that maximizes here. In the
  original all buttons stay.
- **Dialogs** have their title bar at the right side in the original, narrow and
  without a title. Here they look like other windows, since their title could
  not be seen otherwise.
- **The upper corners** resize the window in the original. Here they do not: the
  title bar moves the window from end to end.
- **Focus of controls:** a theme for windows has none. The line of the focus is
  chosen.
- **Dark variant:** the theme has none. The dark colors here are chosen.
- **Accent:** the theme has fixed images. Here the blue is replaced by the
  system's accent.
- **Pressed drop-downs:** only the part with the arrow is lit from below, since
  NewGUI draws the rest of the button as at rest.
- **Sliders:** the part before the value is colored only if the program gives a
  color for it.
- **Progress bars** without a known end do not move: a look gets no course of
  time.
- **Bars in the cells of a list** have a pale tone of the color of progress
  bars, since NewGUI writes text over them.
- **Links** are blue, violet once visited, and lighter in dark colors. The theme
  has none.
- **Invalid text field** has a red line, `#B00020`, or `#FF8A8A` in dark colors.
  The theme has no color for it.

## Measuring again {#measuring}

`libsawfishlook/tools/measure/` holds what the values were measured with: a
container with packages of Debian 3.1, `controls.py`, which opens windows, moves
the mouse and takes the pictures, and the scripts that start it without a screen
or a network. The packages come from Debian's archive; `SHA256` has the checksum
of each. Sawfish is under the GNU General Public License. The repository
contains nothing of it.

```sh
cd libsawfishlook/tools/measure
docker build -t sawfish-measure .            # downloads the packages
./run.sh ~/measure > ~/measure.txt          # needs Python with Pillow
```

The text shows the parts of the pictures the values were read from, a character
for each pixel, with the colors below. The pixels of window frames in the look's
tests are from these pictures.
