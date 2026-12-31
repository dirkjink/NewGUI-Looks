# The look Glider

`libgliderlook` draws NewGUI's controls and window frames after Glider, a theme
of GNOME 2 for GTK and the window manager Metacity: plain surfaces with two fine
lines around them, in the warm gray of GNOME's older themes, and a steel blue
title bar with square buttons. Its ID is `glider`, its display name "Glider". It
needs only the core drawing profile (conformance level C1), so it runs on every
backend of NewGUI.

**Typical operating system:** Linux and BSD with GNOME 2, such as Debian 3.1, in
which it was measured. The theme is one of those in the package `gnome-themes`,
not the one GNOME starts with.

![NewGUI's gallery in the look Glider: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-glider-light.png)

The values below were measured in Debian 3.1, from the pixels of a small program
that shows GTK's controls, menus and windows in every state. The code is written
from these numbers. It contains no code, theme file, image or font of the theme,
GTK or Metacity. The look is not made by those who made them, and differs from
the original [in some places](#differences).

GNOME's Glider joins a theme for GTK's engine Smooth with a window frame for
Metacity, both of that name. Here the frame is a part of the look.

How to see the look in NewGUI's gallery, and why icons of buttons can be missing
with a plugin, is the same as for [the Yaru look](yaru-look.md#gallery); the
target is `libgliderlook_plugin`, the file `ngui-look-glider.so` and the look
`glider`.

## Surfaces {#surfaces}

Every edge is made of two lines. A raised surface has a middle and a white line
above and at the left, a middle and a dark one below and at the right:

| Part, from the edge inwards | Raised | Sunken |
| --- | --- | --- |
| Above and at the left | `#D1CFC8`, `#FFFFFF` | `#D1CFC8`, `#A39E90` |
| Below and at the right | `#A39E90`, `#D1CFC8` | `#FFFFFF`, `#D1CFC8` |

The original makes these colors from that of the surface: with a fifth more
lightness and saturation for the light line, with a third less for the dark one,
and halfway between them for the middle one. Buttons, handles and chosen items
of menus get a little darker downwards, from 1.05 to 0.95 times their color;
those that stand upright, such as the handle of an upright scroll bar, do so to
the right. Tabs, lanes and fields have one color.

## Controls {#controls}

| State | A button |
| --- | --- |
| At rest | raised, `#EAE8E3`, with a black label |
| Under the mouse | raised, `#F2F0EB` |
| Pressed or on | sunken, `#BAB5AB`; the label stays where it is |
| Disabled | as at rest, with a gray label over a white copy of it |
| With the focus | a blue line around it; the button is smaller by that |
| Default button | a small blue triangle in its upper left corner |

Flat buttons, as in tool bars, show nothing of this until the mouse is over
them. A drop-down is a button with a groove near its end and two arrows behind
it, one up and one down.

Check boxes are white and sunken, with a black tick when they are on; radio
buttons are white disks with a black one inside. They stay white when they are
disabled, only the mark turns gray; under the mouse their edges change like
those of a button. Text fields and lists are white and sunken. The two small
buttons beside a number stand above each other, each with an arrow.

Sliders, scroll bars and progress bars lie in sunken lanes. Those of sliders and
scroll bars are `#BAB5AB`, those of disabled sliders and of progress bars have
the color of windows. The handles are raised, with three small dimples in a row;
under the mouse and while they are dragged they are lighter. With nothing to
scroll there is no handle, and the arrows are gray. The part of a progress bar
that is done is blue.

The chosen tab has the color of windows and stands 2 pixels above the others,
which are `#BAB5AB`. Neighbors share a line. A groove surrounds a group of
controls; its label is plain.

## Menus {#menus}

Menus and menu bars are raised, in the color of windows. The chosen item and an
open title of a menu bar are blue in a dark line, with white text. An item that
is on has the check box of the look before its label. There is no shadow.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, menus, buttons | `#EAE8E3` | `#3C3C3C` |
| Under the mouse | `#F2F0EB` | `#484848` |
| Pressed, lanes, tabs behind | `#BAB5AB` | `#303030` |
| Text, signs | `#000000` | `#E6E6E6` |
| Disabled text | `#565248` | `#8C8C8C` |
| Lists, text fields | `#FFFFFF` | `#262626` |
| Disabled text fields | `#DEDCD7` | `#303030` |
| Edges: middle, light, dark | `#D1CFC8`, `#FFFFFF`, `#A39E90` | `#383838`, `#484848`, `#282828` |
| Chosen rows, focus, default button | `#7590AE` | the same |
| Tool tips | `#FFF1BE` with black text | the same |
| Window frame | see [below](#frame) | the same title bar |

The light colors are measured, the dark ones are chosen: the theme has none. How
the engine shades them was measured with a desktop of these colors.

The accent of the system takes the place of `#7590AE`, in the window frame too.
The text on it is white or black, whichever can be read better.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use,
rounded to whole pixels; lines, scroll bars and window frames do not.

| Part | Size |
| --- | --- |
| Button | a line of the font, and 8 |
| Drop-down | a line of the font, and 10; the groove 21 from its end |
| Text field | a line of the font, and 8 |
| Check box, radio button | 14, 13 |
| Slider | 19 high; the handle 31 × 15 |
| Switch | 38 × 19 |
| Progress bar | 20 high; what is done 2 inside it |
| Tab | a line of the font, and 12 with the lines of the page |
| Item of a menu | a line of the font, and 5; its label 24 from the left |
| Titles of columns | 23 |
| Scroll bar | 19; its buttons and its handle 15 wide |
| Dimples | 3 × 3, one every 5 pixels |
| Title bar | 21 with the lines around it |
| Window frame | 5 at the sides and below |
| Square buttons of a window | 15 × 15, one every 17 pixels |

The size of switches is chosen, all others are measured.

## Window frame {#frame}

| Part | With the focus | Without it |
| --- | --- | --- |
| Outer line | black | black |
| Second line, above and at the left | `#D8E3EF` | `#FFFFFF` |
| Second line, below and at the right | `#536578` | `#ABA698` |
| Title bar, downwards | `#859FBB` to `#5C7084` | `#EAE8E3` |
| Sides, over 32 rows; below that | `#536578` to `#B0BCC9` | `#EAE8E3` |
| Line around the content | black; its corners `#3A4149`, `#4E5E6F` | – |
| Title | white, with three dark copies | the text, mixed with `#EAE8E3` |

The original makes the blue ones from its color for what is chosen, and so does
the look with the accent. The title stands in the middle between the left end of
the content and the buttons. The buttons are the raised squares of the controls,
with a bar, a window or a cross in `#3A3A38`; under the mouse they are lighter,
and pressed they are sunken. A window that cannot be resized has no button that
maximizes, and the one beside it moves up.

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
- **Dark variant:** the theme has none. The dark colors are chosen; their edges
  follow what the engine makes of them. The blue stays, while the engine gives
  chosen items of menus and progress bars a gray then.
- **Accent:** chosen items of menus and progress bars always keep their blue in
  the original. Here they follow the system's accent, as chosen rows and the
  window frame do in both.
- **The button at the left**, which opens the menu of the window, is missing.
  NewGUI has no such button. The title stands a little further to the left
  instead.
- **A title that is too long** ends in an ellipsis.
- **Focus:** drop-downs, the handles of sliders and lists have a blue line. In
  GTK nothing shows it there but the row that is chosen.
- **Focus of check boxes and radio buttons** is a line around the mark. GTK
  draws it around the label too.
- **Drop-downs** follow GTK's option menus. Its newer combo boxes have one arrow
  on a surface of its own.
- **Handles of sliders** cover the end of the lane when they are there, as
  NewGUI places them.
- **The white copy below disabled text** is missing in dark windows and beside
  an icon.
- **A chosen row** keeps the accent when its list has no focus. In GTK it turns
  to an olive gray, `#807D74`, with black text.
- **Chosen text** has a pale tone of the accent behind it, because NewGUI keeps
  the color of the text.
- **Radio items of a menu** have the check box of the others: NewGUI does not
  tell the look what an item is.
- **The line around a menu** is drawn by NewGUI, a pixel around the look's own
  edge.
- **Sliders:** the part before the value is colored only if the program gives a
  color for it. GTK never colors it.
- **Progress bars** without a known end do not move: a look gets no course of
  time. A color the program gives tints the bar.
- **Bars in the cells of a list** have a pale tone of the accent, since NewGUI
  writes text over them.
- **Switches** have no model in GTK 2: a lane, blue where it is on, with a
  handle like that of a slider.
- **Links** are blue, violet once visited, and lighter in dark colors. They were
  not measured.
- **Invalid text field** has a red line, `#B00020`, or `#FF8A8A` in dark colors.
  GTK has no color for it.

## Measuring again {#measuring}

`libgliderlook/tools/measure/` holds what the values were measured with: a
container with packages of Debian 3.1, `controls.py` and `frames.py`, which show
GTK's controls and windows and take the pictures, `mouse.py`, which moves the
mouse and drags the edges, and the scripts that start it all without a screen or
a network. The packages come from Debian's archive; `SHA256` has the checksum of
each. The theme and Metacity are under the GNU General Public License, GTK is
under the GNU Lesser General Public License. The repository contains nothing of
them.

```sh
cd libgliderlook/tools/measure
docker build -t glider-measure .    # downloads the packages
./run.sh ~/measure > ~/measure.txt  # needs Python with Pillow
```

The text shows what a drag at each part of the frame did, position and size
before and after, then the parts of the pictures the values were read from, a
character for each pixel, with the colors below, and the colors along the
surfaces, in the theme's colors, with a green accent and in dark colors.
`names.txt` beside the pictures has the sizes GTK's controls ask for. The pixels
in the look's tests are from these pictures.
