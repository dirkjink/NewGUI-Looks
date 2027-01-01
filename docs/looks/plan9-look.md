# The look Plan 9

`libplan9look` draws NewGUI's controls and window frames after Plan 9: flat boxes with a
thin black line, a thick frame in green blue around the active window, pale green menus,
and the pale blue bars and pale yellow pages of the editor Acme. Its ID is `plan9`, its
display name "Plan 9". It needs only the core drawing profile (conformance level C1), so it
runs on every backend of NewGUI.

**Typical operating system:** Plan 9 from Bell Labs and its successor
[9front](https://9front.org/).

![NewGUI's gallery in the look Plan 9: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-plan9-light.png)

Plan 9 has no single set of controls. The look takes each part from the program or library
that has it:

| Part | Taken from |
| --- | --- |
| Window frames, menus, the colors of the dark variant | rio, the window system |
| Title bars, menu bars, lists, scroll bars, the line between two views | Acme, the editor |
| Buttons, check boxes, radio buttons, text fields, groups | `libpanel`, the controls of the browser Mothra |
| What is on, tabs, sliders | `libcontrol`, the system's library of controls |

The values below were measured in 9front, release 11952, from the pixels of these programs
and of two small ones that show the controls, once with rio's own colors and once with those
of its option `-b`. The code is written from these numbers. It contains no code, image or
font of Plan 9. The name says what the look was measured from. The look is not made by those
who make Plan 9 or 9front, and differs from their programs [in many places](#differences).

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libplan9look_plugin`,
the file `ngui-look-plan9.so` and the look `plan9`.

## Controls {#controls}

| State | A button |
| --- | --- |
| At rest | the window's color with a line of 1 around it |
| Under the mouse | the same |
| Pressed | gray |
| On | yellow; in dark colors purple with black text |
| With the focus | a line of 2 in the accent inside the border |
| Default button | a border of 2 |
| Disabled | line and text gray |

Drop-downs are such buttons with a triangle. Flat buttons, as in tool bars, show a border
only when they are pressed, on or have the focus. A check box that is on has a cross, a radio
button a square; without a mark both are the same box, as in the original. Text fields keep
their line with the focus, which only the cursor shows. The thumb of a slider is a black
square in a box. Tabs are buttons in a row; the chosen one is yellow without a border, and
no line surrounds the page.

A scroll bar is a dark lane without arrows. The light part shows what one sees of the whole,
with a line at its left. Where there is nothing to scroll, the whole lane is light.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, controls, text fields | `#FFFFFF` | `#000000` |
| Text, lines, marks | `#000000` | `#FFFFFF` |
| Disabled text and lines | `#999999` | `#666666` |
| Pressed controls, progress | `#777777` | `#777777` |
| Buttons and switches that are on | `#FFFF00` | `#8888CC` |
| The chosen tab | `#FFFF00` | `#52527A` |
| Lists, tool tips | `#FFFFEA` | `#000000` |
| Chosen rows, with black text | `#EEEE9E` | `#8888CC` |
| Chosen text | `#EEEE9E` | `#52527A` |
| Scroll bars | `#99994C` | `#666666` |
| Title bars, menu bars, titles of columns | `#EAFFFF` | `#222222` |
| The chosen title of a menu bar | `#9EEEEE` | `#8888CC` |
| Boxes and the line of a title bar | `#8888CC` | `#666666` |
| Menus | `#EAFFEA`, with black text | `#0F220F`, with white text |
| The line around menus | `#88CC88` | `#88CC88` |
| Chosen items of menus | `#448844`, with text in `#EAFFEA` | the same |
| Frame of the active window | `#55AAAA` | `#8888CC` |
| Frame of the others | `#9EEEEE` | `#222222` |
| Title of the others | `#666666` | `#999999` |

The accent of the system takes the place of the frame's color. The frame of the other windows
is a paler tone of it, or a darker one in dark colors. The focus and progress bars have the
accent too.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use, rounded to
whole pixels; lines, scroll bars and window frames do not.

| Part | Size |
| --- | --- |
| Button, drop-down | a line of the font, and 6 |
| Tab bar | a line of the font, and 9 |
| Check box, radio button | 16; the cross 10, the square 8 |
| Slider | a groove of 16, with a thumb of 16 × 16 |
| Marks of a slider | 4 |
| Switch | 34 × 16 |
| Progress bar | 16 high |
| Item of a menu | a line of the font, and 2 |
| Line around a menu, below a menu bar | 2 |
| Scroll bar | 12 |
| Line between two views | 2, with a box of 16 at its upper or left end |
| Window frame | 4 |
| Title bar | 20, and a line of 1 below it |
| Buttons of a window | 14, with a line of 2 and 3 apart |

## Window frame {#frame}

The frame is rio's: 4 pixels in one color, which alone tells the active window. A window of
rio has nothing more. Because the windows of other systems have a title, the look puts a bar
like the one above each text in Acme inside the frame, with the title at the left. At its
right end are the buttons that minimize, maximize and close, boxes like the one in Acme by
which one moves a text. Pressed, such a box is filled. What would do nothing is left out.
Windows without a title bar have the frame alone.

The frame resizes the window, by the corner within 20 pixels of it. There is no shadow.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; all labels are plain. How a program or the user switches fonts is
described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **The source:** only 9front, release 11952, with the font `vga/unicode` was measured. The
  Plan 9 of Bell Labs and other releases may differ.
- **One look from several programs:** in Plan 9, Acme, Mothra and rio each have colors and
  controls of their own. Here they are together in every window.
- **Dark variant:** rio's option `-b` changes only rio's own windows; Acme and programs with
  controls stay light. The dark colors of lists, title bars, menu bars, scroll bars and of what
  is on are derived from those of rio.
- **Menus in dark colors** are pale green in rio too. Here they are dark green, because NewGUI
  writes the titles of a menu bar and the text of drop-downs in the color of the menus' items.
- **Accent:** it takes the place of the frame's color. Plan 9 has no such setting.
- **Title bar and its buttons:** rio has none; one moves, hides and closes windows with a menu.
  Those here are made from Acme's parts.
- **Scroll bars** are at the right of a view, where NewGUI puts them. In Plan 9 they are at the
  left. They move by the left button; in Plan 9 each of the three buttons scrolls in a way of
  its own.
- **Menus** open from a menu bar or at a click with the right button, and their text stands at
  the left. In Plan 9 they open while a button is held, at the item chosen last, with their
  text in the middle.
- **Line between items of a menu** is NewGUI's. Plan 9 has none.
- **Radio items of a menu** have a cross like the others: NewGUI does not tell the look which of
  the two an item is.
- **Check boxes and radio buttons** have their label beside the box. In `libpanel` box, mark
  and label are one button.
- **Focus** is a line in the accent. In Plan 9 nothing marks what gets the keys but
  the cursor of a text field; in Acme it is what is below the mouse.
- **Default button** has a thicker border, disabled controls are gray. Plan 9 has neither.
- **Text fields** stay white when pressed. In `libpanel` they turn gray as long as the button
  is held.
- **Drop-downs** are buttons with a triangle. The menus `libpanel` pulls down did not open when
  measured. Their text stands about a pixel below the middle, because NewGUI places it like an
  item of a menu.
- **Spinners, switches, trees, titles of columns, progress bars, tool tips and mixed check
  boxes** have no model in Plan 9 and are made from its other parts.
- **Sliders:** the part before the value is colored only if the program gives a color for it.
- **Groups** have their title in the upper line. In `libpanel` it stands inside.
- **The box of a line between two views** is at its end and moves the line only. In Acme it
  belongs to a column and moves that.
- **Links** are blue, and lighter in dark colors. **Invalid text fields** have a red line,
  `#C00000`, or `#FF6060` in dark colors. Neither color was measured.
- **Fonts:** Plan 9's own are drawn pixel by pixel. The look shows those of the desktop.

## Measuring again {#measuring}

`libplan9look/tools/measure/` holds what the values were measured with: a container with the
machine emulator QEMU and the image of 9front, `panels.c` and `controls.c`, which show the
controls of the two libraries, and the scripts that start 9front without a screen or a network,
move its mouse and take the pictures. The programs are compiled in 9front itself. It is under
the MIT License and other free licenses. The repository contains nothing of it.

```sh
cd libplan9look/tools/measure
docker build -t plan9-measure .          # downloads about 250 MB
./run.sh ~/measure > ~/measure.txt       # needs /dev/kvm, and Python with Pillow
```

It takes about a minute. The text shows the parts of the pictures the values were read
from, a character for each pixel, with the colors below.
