# The look Smokey

`libsmokeylook` draws NewGUI's controls and window frames after Smokey Blue, a
theme of GNOME 2 for GTK and the window manager Metacity: light gray surfaces
with fine stripes, everything one touches or chooses in a smoky blue, and a
title bar like dark glass with streaks of light and round buttons in it. Its ID
is `smokey`, its display name "Smokey". It needs only the core drawing profile
(conformance level C1), so it runs on every backend of NewGUI.

**Typical operating system:** Linux and BSD with GNOME 2, such as Debian 3.1, in
which it was measured. The theme is one of those in the package `gnome-themes`,
not the one GNOME starts with.

![NewGUI's gallery in the look Smokey: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-smokey-light.png)

The values below were measured in Debian 3.1, from the pixels of a small program
that shows GTK's controls, menus and windows in every state. The code is written
from these numbers. It contains no code, theme file, image or font of the theme,
GTK or Metacity. The look is not made by those who made them, and differs from
the original [in many places](#differences).

How to see the look in NewGUI's gallery, and why icons of buttons can be missing
with a plugin, is the same as for [the Yaru look](yaru-look.md#gallery); the
target is `libsmokeylook_plugin`, the file `ngui-look-smokey.so` and the look
`smokey`.

## Surfaces {#surfaces}

In the original the surfaces of controls are images. Here each is a gradient of
four colors, which were read from a row or a column of the image where its
change gets faster or slower:

| Surface | Colors | Line around it | Where |
| --- | --- | --- | --- |
| Gray | `#DCDCDC`, `#D8D8D8`, `#D8D8D8`, `#CFCFCF` from the top down, lighter at the left | `#98989B` | buttons, drop-downs, titles of columns |
| Blue | `#C9CAD2`, `#C5C6CF`, `#C0C1CC`, `#A2A4B8` from the top down, lighter at the left | `#5F5E76` | the same under the mouse, the chosen item of a menu, progress bars |
| Dark blue | `#A3A6B9`, `#AAACBD`, `#A9ABBC`, `#9EA0B5` from the top down, darker at the left | `#5F5E76` | what is pressed or on |
| Blue handle | `#C8C9D1` at the upper left to `#9598B0` at the lower right | `#5F5E76` | handles of sliders and scroll bars and the buttons of these, radio buttons that are on |
| Gray handle | `#E2E2E2` at the upper left to `#CFCFCF` at the lower right | `#98989B` | check boxes and radio buttons that are off, handles that are disabled |
| Lane | `#E0E0E0` to `#D1D1D1` across it | `#98989B` | below sliders and scroll bars |
| Tab | `#E2E2E2` to `#CCCCCC` from the left to the right; the chosen one `#AFB1BF`, `#A5A7B7`, `#8A8DA5`, `#999CAF` | `#98989B`; `#5F5E76`, twice as wide | tabs |

Stripes lie over all but the handles and lanes: every fourth row of pixels is a
little darker. All corners are square.

## Controls {#controls}

| State | A button |
| --- | --- |
| At rest | gray, with a black label |
| Under the mouse | blue |
| Pressed or on | dark blue; the label stays where it is |
| Disabled | as at rest, with a gray label |
| With the focus | every other pixel of a line 3 from the edge is black |
| Default button | a line twice as wide |

Flat buttons, as in tool bars, show nothing of this until the mouse is over
them. A drop-down is a button with two small triangles at its end, one up and
one down.

Check boxes and radio buttons have a gray shadow at the right and below. On they
are blue, with a nearly white cross or dot. The mouse does not change them. Text
fields and lists are white and sunk, with a dark line inside the gray one above
and at the left; a text field with the focus has a line in the accent in it.

The handles of sliders and scroll bars are as wide as their lanes. The mouse
does not change them. The arrows of a scroll bar stand on blue buttons, which
get darker while they are held.

The chosen tab stands 2 pixels above the others. Neighbors share a line. The
page below is raised. The triangle in the title of a column points down when the
smallest value is at the top.

## Menus {#menus}

Menus and menu bars have the color of windows with the stripes, and a light and
a dark edge. The chosen item and an open title of a menu bar are blue with a
line around them, and their text stays black. The mark of an item is a tick in
the color of its label.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, menus; their stripes | `#E5E5E5`; `#DBDCE0` | `#3A3B3F`; `#35363A` |
| Text, signs on buttons | `#000000` | `#E8E8EA` |
| Disabled text | `#757575` | `#9A9A9E` |
| Lists, text fields; disabled | `#FFFFFF`; `#CED0D7` | `#26272A`; `#36373C` |
| Chosen rows, line of the focus in a field | `#8A8AA0` | the same |
| Edges, light | `#FFFFFF`, `#DCDAD5` | `#5C5D62`, `#46474B` |
| Edges, dark | `#9E9A91`, `#000000` | `#5A5B5F`, `#17181A` |
| Gray surfaces | as above | 36 percent as bright |
| Blue surfaces, title bar | as above | 52 percent as bright |
| Line around gray surfaces | `#98989B` | `#77777B` |
| Line around blue surfaces | `#5F5E76` | `#9C9CB6` |
| Line around a window | `#686E83` | `#3A3B47` |
| Title; without the focus | `#000000`; `#414552` | `#E8E8EA`; `#B4B5BC` |
| Tool tips | `#EEE1B3` | `#4A4733` |

The light colors are measured, the dark ones are chosen.

The accent of the system takes the place of `#8A8AA0`. Every blue color, that of
the title bar too, then gets the tone of the accent and keeps its brightness, so
that the text on it can be read as well as before.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use,
rounded to whole pixels; lines, scroll bars and window frames do not.

| Part | Size |
| --- | --- |
| Button | a line of the font, and 10 |
| Drop-down | a line of the font, and 12 |
| Text field | a line of the font, and 8 |
| Check box, radio button | 12, and 1 for the shadow; the cross 6 × 6, the dot 5 × 5 |
| Slider | 16 high; the handle 32 × 14 between the lines of the lane |
| Switch | 36 × 16 |
| Progress bar | 16 high |
| Tab | a line of the font, and 7 with the line of the page |
| Item of a menu | a line of the font, and 6; its label 18 from the left |
| Titles of columns | 25 |
| Scroll bar | 16 |
| Knobs between two views | up to seven, 3 × 3, one every 5 pixels |
| Title bar | 19 with the line around the window |
| Window frame | 3 at the sides and below |
| Round buttons of a window | 14 × 15, one every 18 pixels |

Switches and progress bars are chosen, all others are measured.

## Window frame {#frame}

A line surrounds the window. Inside it the frame has the color of windows with
their stripes, two pixels wide. The title bar gets darker over its upper seven
rows, from `#DADCE4` to `#5B6073`, and lighter again over the others, from
`#5F6578` to `#8890A9`. Streaks of light lie over it, one every 12 pixels, each
10 wide and leaning by 4 pixels to the right. At the left end nothing is to be
seen of them; they are strongest between the middle and the buttons, where they
add an eighth of white.

The buttons are disks of the same glass: the upper half of the rim is darker and
the lower one lighter than the bar. Their signs are black: a cross, a ring that
maximizes and a small dot that minimizes. The mouse changes nothing; pressed,
the whole disk gets darker. A window that cannot be resized has no button that
maximizes, and the one beside it moves up; one that can only be closed has the
cross alone. All that is as in the original. Without the focus only the title
changes, from black to a dark gray.

The frame and the upper 3 rows of the title bar resize the window, by the corner
within 20 pixels of it. The rest of the title bar moves it. Windows without a
title bar have the frame all around. There is no shadow around the window.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; labels and titles are plain. How a program or the user switches fonts
is described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **The version:** only Debian 3.1 was measured, with GTK 2.6.4, Metacity 2.8.8,
  GNOME's themes 2.8.2 and the font Bitstream Vera Sans. Other releases can look
  different.
- **Surfaces** are gradients, not images. Fine structures of the images, such as
  an uneven change of the streaks from one to the next, are missing.
- **Dark variant:** the theme has none; its images stay light in dark windows.
  The dark colors are chosen.
- **Accent:** the images of the controls are always blue. Only the window frame,
  chosen rows and progress bars follow GTK's color for what is chosen. Here all
  blue surfaces follow the system's accent.
- **Brightness of the title bar:** in the original it gets lighter and darker
  with that color. Here it stays as it is with the theme's own blue.
- **The background of windows** has the stripes only in menus, menu bars and the
  frame. NewGUI fills all others with one color.
- **The stripes** begin anew in each control. In GTK those of the background go
  through the whole window.
- **The button at the left**, which opens the menu of the window, is missing.
  NewGUI has no such button. The title begins further to the left instead.
- **A title that is too long** ends in an ellipsis.
- **The upper corners** of the frame resize the window. A drag there did nothing
  in the original.
- **Drop-downs** follow GTK's option menus. Its newer combo boxes have one
  triangle behind a line.
- **Buttons of a spinner, progress bars and check boxes that are neither on nor
  off** are drawn in the surfaces of the theme. The theme has none for them, and
  GTK draws them in its default style, the progress in another blue.
- **Disabled text** is flat. In GTK it has a white edge below.
- **Handles of disabled sliders** are plain. In GTK a short line lies in their
  middle.
- **Focus of check boxes and radio buttons** is a line inside them. GTK draws
  dots around the label.
- **Focus of a list** is a line in the accent around it, because NewGUI does not
  draw one around the row. In GTK dots surround the row.
- **Tabs:** the first row of a tab in GTK, a pale line above the image, is
  missing.
- **With nothing to scroll** the buttons of a scroll bar are gray and there is
  no handle. In GTK they stay blue.
- **Chosen text** has a pale tone of the accent behind it, because NewGUI keeps
  the color of the text.
- **Radio items of a menu** have the tick of the others: NewGUI does not tell
  the look what an item is.
- **Sliders:** the part before the value is colored only if the program gives a
  color for it. GTK never colors it.
- **Progress bars** without a known end do not move: a look gets no course of
  time.
- **Bars in the cells of a list** have a pale tone of the accent, since NewGUI
  writes text over them.
- **Switches** have no model in GTK 2: a lane that is blue where it is on, with
  a gray handle.
- **Links** are blue, violet once visited, and lighter in dark colors. They were
  not measured.
- **Invalid text field** has a red line, `#B00020`, or `#FF8A8A` in dark colors.
  GTK has no color for it.

## Measuring again {#measuring}

`libsmokeylook/tools/measure/` holds what the values were measured with: a
container with packages of Debian 3.1, `controls.py` and `frames.py`, which show
GTK's controls and windows and take the pictures, `mouse.py`, which moves the
mouse and drags the edges, and the scripts that start it all without a screen or
a network. The packages come from Debian's archive; `SHA256` has the checksum of
each. The theme and Metacity are under the GNU General Public License, GTK is
under the GNU Lesser General Public License. The repository contains nothing of
them.

```sh
cd libsmokeylook/tools/measure
docker build -t smokey-measure .      # downloads the packages
./run.sh ~/measure > ~/measure.txt    # needs Python with Pillow
```

The text shows what a drag at each part of the frame did, position and size
before and after, then the parts of the pictures the values were read from, a
character for each pixel, with the colors below, and the colors along the
surfaces. `names.txt` beside the pictures has the sizes GTK's controls ask for.
The pixels in the look's tests are from these pictures.
