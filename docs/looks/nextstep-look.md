# The look NeXTSTEP

`libnextsteplook` draws NewGUI's controls like those of NeXTSTEP, the system of
the NeXT computers from 1989 on, as GNUstep carries them on, and its window
frames like the window manager Window Maker. It has four grays, black and white
among them: raised and sunken surfaces, white for what is pressed or selected,
and a black title bar. Its ID is `nextstep`, its display name "NeXTSTEP". It
needs only the core drawing profile (conformance level C1), so it runs on every
backend of NewGUI.

**Typical operating system:** NeXTSTEP and its successor OPENSTEP.

![NewGUI's gallery in the look NeXTSTEP: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-nextstep-light.png)

The values below were measured in Ubuntu 26.04 with GNUstep's GUI library 0.32.0
and Window Maker 0.96.0, from the rendered pixels of GNUstep's controls and of
Window Maker's frame. NeXTSTEP itself was not measured. The code is written from
these numbers. It contains no code, image or icon of GNUstep, Window Maker or
NeXTSTEP; the first two are under the LGPL and the GPL.

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libnextsteplook_plugin`,
the file `ngui-look-nextstep.so` and the look `nextstep`.

NeXTSTEP has one variant: the look shows it also when the system or the
application asks for a dark one.

## Surfaces {#surfaces}

The edge of a control has two lines on every side:

| Edge | Above and at the left, from outside | At the right and below, from outside |
| --- | --- | --- |
| Raised: buttons, check boxes, thumbs, pages of tabs | white | black, dark gray |
| Pressed; progress bars, lists | dark gray, black | white, light gray |
| Text fields | dark gray, dark gray | white, light gray |
| Around a group | dark gray, white | white, dark gray |

The corners two sides share belong to the ones below and at the right. What is
pressed or on is white inside; what is only on stays raised.

## Colors {#colors}

| Part | Color |
| --- | --- |
| Windows, controls, menus, lists | `#AAAAAA` |
| Text; disabled text | `#000000`; `#555555` |
| Text field; disabled | `#FFFFFF`; `#AAAAAA` |
| Selected row or menu item, pressed button | `#FFFFFF` |
| Selected text | `#AAAAAA` |
| Groove of sliders and scroll bars | `#808080` |
| Progress bar | `#555555` |
| Titles of columns, their text | `#555555`, `#FFFFFF` |
| Title bar, its light and dark edge, its text | `#000000`, `#B6B6B6`, `#616161`, `#FFFFFF` |
| Without the focus | `#AAAAAA`, `#FFFFFF`, `#555555`, `#000000` |
| Tool tip | `#FFFFE6`, `#000000` |

NeXTSTEP has no accent color. If the system or the application gives one, it
takes the place of the black of the title bar; progress bars and switches that
are on get it at two thirds over white, which makes the measured dark gray of
black. The edges of such a title bar lie between those measured on black and on
light gray, by its brightness, and its text is black or white. All else stays
gray.

## Sizes {#sizes}

In pixels at 10 pt (13.3 pixels). Sizes of controls follow the font in use,
rounded to whole pixels; lines and bars do not.

| Part | Size |
| --- | --- |
| Button, text field | 23 high, 24 high |
| Drop-down | 28 high; its sign is a raised bar of 9 × 6 with a shadow 2 below and beside it |
| Check box, radio button | 15, 16 |
| Slider | thumb 19 × 14 with a line across its middle |
| Progress bar | 18 |
| Bar of a tab view | 24; the sides of a tab lean by 8 |
| Menu | items 21 high with the black line below, label 17 from the edge |
| Column title | 20 with the black line below |
| Scroll bar | 18: buttons and thumb 16, and a pixel on either side |
| Window frame | a line of 1 around it |
| Title bar | 25 and a black line above and below; buttons of 25, symbols of 10 |
| Bar that resizes the window | 8, its corners 29 long |

The focus is a dotted line inside the edge of a button and around a check box.
The mouse alone changes nothing. Nothing has a shadow.

## Window frame {#frame}

The button at the left minimizes the window, the one at the right closes it.
There is none that maximizes, in NeXTSTEP as in Window Maker. Only the bar below
the content resizes the window: its middle downwards, its ends sideways too. A
window that cannot be resized has no such bar.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; it was measured with Noto Sans of 10 pt, not with NeXTSTEP's
Helvetica. How a program or the user switches this is described for
[the Adwaita look](adwaita-look.md#fonts). The titles of windows and columns are
bold.

## Differences from the original {#differences}

- **Menus** are at the top of the window and open downwards. NeXTSTEP has one
  menu for a program, a column at the edge of the screen; NewGUI decides that.
- **Items of a menu** have their edge only when selected. NeXTSTEP's are raised
  at rest too, but NewGUI lets the look draw only the selected one.
- **Scroll bars** are at the right and have a button at each end. NeXTSTEP's are
  at the left with both buttons at one end; NewGUI decides that too.
- **Groove of a slider** is as thin as NewGUI's slider makes it; in NeXTSTEP the
  thumb lies inside.
- **Drop-downs** are 28 high instead of 24, because NewGUI's text lies lower in
  them. **Tabs** are 24 high instead of 17 for the same reason, and their upper
  corners are not rounded.
- **Between on and off** a check box shows a bar. GNUstep shows the same mark as
  for on.
- **Text field and list with the focus** have a black line in place of the outer
  dark gray one. GNUstep shows only the cursor.
- **Spinner** has its buttons beside each other, with NewGUI's signs on them.
- **Flat buttons** show their edge under the mouse. A button without any sign
  could not be found.
- **Switches** look like a short slider, dark when on. NeXTSTEP has none.
- **Invalid text field** has a dark red line around it, `#A00000`; NeXTSTEP has
  no color for errors. **Links** have the text's color.
- **Lines between the rows** of a list with columns have NewGUI's color, a little
  lighter than the measured `#808080`, and there are none between the columns.

## Measuring again {#measuring}

`libnextsteplook/tools/measure/` holds what the values were measured with: a
container with the packages of Ubuntu 26.04 of a fixed day, a program that shows
GNUstep's controls, and the scripts that run it and Window Maker without a
screen. They write pictures and the colors in them:

```sh
cd libnextsteplook/tools/measure
docker build --build-arg UID="$(id -u)" -t nextstep-measure .
./run.sh ~/measure > ~/measure.txt     # needs Python with Pillow
```

For a newer version, change the day (`SNAPSHOT`) in the `Dockerfile` and compare
the text files.
