# The look GEM

`libgemlook` draws NewGUI's controls and window frames after GEM, the desktop of the
Atari ST, as it looks on the computer's black and white screen: black lines on
white, thicker ones around buttons, black for all that is pressed or chosen, a
shadow behind windows, and dots in the title bar of the active one. Its ID is `gem`,
its display name "GEM". It needs only the core drawing profile (conformance level
C1), so it runs on every backend of NewGUI.

**Typical operating system:** TOS, on Atari's ST computers.

![NewGUI's gallery in the look GEM: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-gem-light.png)

The values below were measured in EmuTOS 1.4, the free rebuild of Atari's TOS, from
the pixels of a small program that shows GEM's controls, menus and windows. EmuTOS
contains the version of GEM that its owner released as free software. Atari's TOS was
not used. The code is written from these numbers. It contains no code, image or font
of EmuTOS or TOS: the signs are drawn from lines. The name says what the look was
measured from. The look is not made by those who made GEM, TOS or EmuTOS, and differs
from them [in many places](#differences).

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libgemlook_plugin`,
the file `ngui-look-gem.so` and the look `gem`.

## Surfaces {#surfaces}

Everything is a white box with a black line. What is pressed, on or chosen exchanges
black and white.

| Line | Used for |
| --- | --- |
| 1 | text fields, check boxes, tabs, lists, groups, menus, scroll bars, windows |
| 2 | buttons, the thicker line of a dialog |
| 3 | the default button |
| 1 and a shadow of 2 | windows with a title bar, drop-downs |

The shadow is black, lies below and at the right, and begins a pixel from the
corners.

GEM has no gray: it leaves out pixels. The look draws the color one sees from a
distance, and keeps the rows of a pattern.

| Pattern in GEM | In the look | Used for |
| --- | --- | --- |
| Every other pixel | the middle of black and white | disabled text and signs, the title without the focus |
| Every other pixel of every other row | rows of that gray | the title bar with the focus |
| Every fourth pixel of every other row | rows a quarter of the way to black | what the thumb of a scroll bar or slider moves in |

A quarter of the way to black is also the color of a pressed control on which NewGUI
keeps the text black: check boxes, radio buttons, drop-downs, the buttons of a
spinner and titles of columns.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, controls, menus, lists, text fields | `#FFFFFF` | `#1E1E1E` |
| Text, lines, signs, what is pressed or chosen | `#000000` | `#E6E6E6` |
| Disabled text and signs | `#808080` | `#828282` |
| Title without the focus | `#808080` | `#8C8C8C` |
| Rows in scroll bars and sliders, pressed drop-downs, selected text | `#BFBFBF` | `#505050` |

The accent of the system takes the place of black in selected rows of lists, the
filled part of progress bars and switches that are on; the text of the rows is black
or white, whichever can be read. Controls and menus stay as they are. The dark
colors are the look's own.

## Sizes {#sizes}

In pixels with a font of 12 pixels, whose lines are about as high as those of GEM's
own font, 16 pixels. Sizes of controls follow the font in use, rounded to whole
pixels; lines, arrows, scroll bars and window frames do not.

| Part | Size |
| --- | --- |
| Button | 22 high, the measured size of the default button |
| Text field, drop-down | 20 high, or what the text needs |
| Check box, radio button | 18 |
| Slider | 16 high; the thumb 14 wide |
| Marks of a slider | 4 |
| Progress bar | 16 high |
| Switch | 32 × 16 |
| Menu | text 16 from the edge, the check mark before it; the bar of the chosen item goes from line to line, that of an open title leaves a pixel free above and below |
| Titles of columns | at least 18 high |
| Scroll bar | 19, with its lines |
| Arrow of scroll bars and drop-downs | an outline of 8 × 10 |
| Focus | a line of 1, a pixel inside the button's; around other controls the line becomes 2 |
| Window frame | 1, and the shadow |
| Frame of a dialog | 1, 2 white, 2 |
| Title bar | 17 and the line below; its buttons are as wide, with a double line beside them |
| Box that resizes a document's window | 19, where the scroll bars meet |

The mouse alone changes nothing but flat buttons.

## Window frame {#frame}

At the left end of the title bar is the button that closes, at the right end are those
that minimize and maximize. Their signs are black boxes of 7 × 11 on which white
lines are a cross (close), a bar (minimize) or a diamond (maximize). Pressed, a
button exchanges black and white. What would do nothing is left out; floating
windows have the button that closes alone. The title is in the middle, with 8 free
pixels at each side. Without the focus the title bar has no dots and its title and
signs are gray. A window for documents has the box that resizes in its lower right
corner, over the content, if it is larger than 38 × 38. Dialogs without a title bar
have the double frame, other windows without one a line.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings. The font of GEM is not used. How a program or the user switches fonts is
described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **The source:** EmuTOS looks like the TOS of the ST in most places, not
  necessarily in all; only EmuTOS was measured. Its versions for larger ROMs show
  controls with edges like the later Falcon; the look has the flat ones.
- **Patterns:** a row of dots is one gray line, and what is disabled is gray.
- **Buttons:** in GEM the line of 2 belongs to buttons that end a dialog, others have
  one of 1. NewGUI does not tell the two apart; the look gives all the thicker one.
- **Radio buttons** are round, black when on. In GEM they are buttons with their label
  inside, of which the chosen one is black; NewGUI writes the label beside them.
- **Text fields** have a line around them. In dialogs GEM mostly shows the places for
  the letters as underscores.
- **Drop-downs** are boxes with the shadow that GEM gives to some boxes, and the arrow of
  a scroll bar. The system measured has none. Their text lies a pixel or two below the
  middle, where NewGUI puts an item of a menu.
- **Focus** of a control is a line. GEM shows only the text cursor; its dialogs are
  worked with the mouse and the return key.
- **What is pressed** is light gray where NewGUI keeps the text's color, and so is
  selected text. GEM has black there.
- **Pressed arrows** of a scroll bar turn black. In GEM they do not change.
- **Windows without the focus** keep their buttons, in gray, and their scroll bars. In
  the version measured they lose both until they are active again.
- **Button that minimizes:** GEM on the ST has none; the sign is the look's own.
- **Resizing:** a window can be resized at every edge, within 4 pixels outside it. GEM
  has only the box in the corner, which the look gives to windows for documents.
- **Line below the title:** GEM's windows can have a line of information there, which
  NewGUI does not know.
- **Menu bar:** in GEM there is one for the whole screen, and its menus open as soon as
  the mouse is over a title. In NewGUI it belongs to the window and opens at a click.
- **Line between items of a menu** is NewGUI's. GEM writes a row of gray dashes.
- **Radio items of a menu** have a check mark like the others: NewGUI does not tell
  the look which of the two an item is.
- **Dark variant:** the colors are the look's own.
- **Tabs, switches, sliders, check boxes between on and off, flat buttons, progress
  bars, spinners, trees, titles of columns, groups, split views** have no model in what
  was measured: buttons of which the chosen one is black, a short slider, a scroll bar
  without arrows, a bar in the box, a line only under the mouse, a box that fills,
  boxes with NewGUI's signs, a triangle that points to the rows, boxes, a line around
  the group, and a line.
- **Invalid text field** has a red line, `#900000`; **links** are blue, and purple
  once visited; **tool tips** are white. None of them has a model on a screen of two
  colors.

## Measuring again {#measuring}

`libgemlook/tools/measure/` holds what the values were measured with: a container
with the emulator Hatari and a compiler for the ST's processor, `controls.c`, which
shows the controls and windows of GEM, and the scripts that start it without a screen
or a network and take its pictures. Emulator and compiler are packages of Ubuntu;
EmuTOS comes from its project under the GNU General Public License and is checked
against its sum. The repository contains none of them.

```sh
cd libgemlook/tools/measure
docker build -t gem-measure .          # about a minute
./run.sh ~/measure > ~/measure.txt     # needs Python with Pillow
```

It takes less than a minute. The text shows the parts of the pictures the values were
read from, a character for each pixel.
