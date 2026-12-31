# The look Human

`libhumanlook` draws NewGUI's controls and window frames after Human, the theme Ubuntu had until
2010: warm gray controls that shine like glass, orange around what the mouse is over and in marks,
sliders and progress bars, and a brown title bar with round corners. Its ID is `human`, its display
name "Human". It needs only the core drawing profile (conformance level C1), so it runs on every
backend of NewGUI.

**Typical operating system:** [Ubuntu](https://en.wikipedia.org/wiki/Ubuntu), 2006 to 2010, such as
Ubuntu 8.04, in which it was measured.

![NewGUI's gallery in the look Human: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-human-light.png)

The values below were measured in Ubuntu 8.04, from the pixels of a small program that shows
GTK's controls, menus and windows in every state: in the theme's colors, with a green in
place of its orange and brown, and with dark windows. The code is written from these numbers. It
contains no code, image or font of the theme, its engine or Metacity. The look is not made by those
who made them, and differs from the original [in many places](#differences).

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libhumanlook_plugin`,
the file `ngui-look-human.so` and the look `human`.

## Tones {#tones}

Lines and surfaces are tones of a few colors: the color with its lightness and its saturation
multiplied by a factor. The look calculates them in the same way, so that they fit any color.

| Tone | Of | Factor |
| --- | --- | --- |
| Line of a button | windows | 0.45 |
| Line of a text field, a slider, a scroll bar | windows | 0.5 |
| Line of a list | windows | 0.667 |
| Line of a menu | windows | 0.692 |
| Line of what is disabled | windows | 0.7 |
| Line below the menu bar | windows | 0.821 |
| Line of what the mouse is over or what has the focus | the accent | 0.65 |
| Glow beside that line | the accent | 1.421 |

## Glass {#glass}

A surface has two gradients that meet in its middle, where the color jumps. These are the factors
of a button, of the color of windows:

| State | Upper edge | Above the middle | Below the middle | Lower edge |
| --- | --- | --- | --- | --- |
| At rest | 1.045 | 1.02 | 0.98 | 1.02 |
| Under the mouse | 1.07 | 1.04 | 1 | 1.04 |
| Pressed or on | 0.94 | 0.917 | 0.885 | 0.912 |
| Disabled | 1.005 | 0.99 | 0.97 | 0.985 |

Tabs, progress bars, switches, the title bar and the buttons of windows are made in the same way
with factors of their own.

## Controls {#controls}

| State | A button |
| --- | --- |
| At rest | a dark line with round corners, a faint shadow below it |
| Under the mouse | lighter, its line in the dark orange, a glow around it |
| Pressed or on | darker, a shade above and light below it |
| With the focus | a line of dots 4 from the edge |
| Default button | the line in the dark orange, and two lines of the glow inside |
| Disabled | a paler line, gray text with a white copy below it |

Flat buttons, as in tool bars, show nothing of this until the mouse is over them. A drop-down is a
button with a line cut into it and behind that two black triangles, one up and one down. Check boxes
and radio buttons are white with a slanting gradient, and orange with a black mark once they are on;
the tick reaches over the box. A text field has a shade inside its line; with the focus the line is
dark orange with the glow inside.

A slider's groove is orange up to the value. The thumbs of sliders and scroll bars have three by
three dots, and at each end a part of its own that turns orange under the mouse. With nothing to
scroll the thumb takes the whole bar. Progress bars are orange with a line every 16 pixels, also in
the part that is still empty.

The chosen tab has the color of the page, is open to it and has an orange line at its outer side; the
others are darker and stand 2 pixels lower. A chosen item of a menu, the open title of a menu bar and
the chosen rows of a list have a pale orange with a gradient, and black text. Groups and separators
are a dark and a light line. The handle between two views has two rows of 16 dots.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, controls | `#EFEBE7` | `#3C3A37` |
| Menus | `#F7F5F3` | a lighter tone of windows |
| Text fields | `#FFFFFF` | `#262422` |
| Lists | `#FAF9F7` | `#262422` |
| Text | `#101010` | `#E6E6E6` |
| Disabled text | `#B1A598` | `#8C8882` |
| Marks, progress, focus: the accent | `#FF6D0C` | the same |
| What is chosen | `#FFD799` | `#6B4A26` |
| Title bar | `#CC863E`, with white text | the same |
| Title bar without the focus | `#EFEBE7`, with dark text | `#3C3A37`, with light text |
| Tool tips | `#F5F5B5`, with black text | the same |

The accent of the system takes the place of the orange and of the brown of the title bar. What is
chosen has then a tone of it: with 55 percent of white, or with 65 percent of the color of windows in
the dark. The text on it is black or white, whichever can be read.

## Sizes {#sizes}

In pixels with a font of 12 pixels. Sizes of controls follow the font in use, rounded to
whole pixels; lines, scroll bars and window frames do not. Buttons, drop-downs, text fields and
progress bars have a pixel of room around their line, for the glow and the shadow.

| Part | Size |
| --- | --- |
| Button | a line of the font, and 13 |
| Drop-down | a line of the font, and 15; its triangles 7 wide |
| Text field | a line of the font, and 11 |
| Check box, radio button | 14 with the glow and the shadow |
| Slider | a groove of 5; the thumb 31 × 15 |
| Switch | 40 × 19 |
| Progress bar | 20 high |
| Tab | a line of the font, and 8 |
| Item of a menu | a line of the font, and 6 |
| Titles of columns | 24 |
| Scroll bar | 15; the arrows 7 wide |
| Dots | 2 × 2, 3 from one to the next |
| Window frame | 5 |
| Title bar | 22 with its lines |
| Buttons of a window | 22 × 16, 2 apart, 3 from the upper edge |

## Window frame {#frame}

A dark line surrounds a border in the color of windows, which has a white edge at the left and a
darker one at the right and below. All four corners are round. The title bar is made like glass, with
a light line above and a dark one below; the title is white, in the middle, with a shadow. At the
right stand the buttons that minimize, maximize and close, made like glass too, with white signs that
have a dark outline. They get lighter under the mouse and much darker when pressed. What would do
nothing is left out.

Without the focus the title bar has the color of windows, a dark title and buttons in the same gray
with dark signs.

The frame and the upper 3 rows of the title bar resize the window, by the corner within 20 pixels of
it.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; all labels and the title of the window are plain. How a program or the user switches
fonts is described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **The source:** only Ubuntu 8.04 was measured, with human-theme 0.18, the engine Ubuntulooks
  0.9.12, GTK 2.12.9 and Metacity 2.22.0. Other releases had other versions of the theme, which can
  look different.
- **Dark variant:** the theme has none, but its engine draws on dark windows too. The dark colors
  here are chosen; most tones of them follow the engine. White edges are much fainter, text fields
  are dark, and marks and arrows outside the orange are light.
- **Accent:** the theme has an orange, a pale orange for what is chosen and a brown for title bars.
  Here one accent takes the place of all three.
- **Window menu:** Metacity has a button with the window's icon at the left end, which opens the
  window's menu. NewGUI does not know it.
- **Items of drop-downs:** the text of a drop-down stands about 2 pixels above the middle, because
  NewGUI places it like an item of a menu.
- **Drop-downs under the mouse** are lighter, but have no orange line: their frame is not told
  where the mouse is.
- **Focus of a drop-down** is the orange line and its glow. In the theme it is dots.
- **Focus of a list** is a line in the dark orange around it, because NewGUI does not draw one
  around the row.
- **Focus of check boxes and radio buttons** is inside the box. The theme draws dots around the
  label.
- **Focus of a slider** is a line of dots in its thumb. The theme draws it around the whole slider.
- **Spinners** have two buttons side by side, with NewGUI's signs. In the theme they are above each
  other, with arrows.
- **Chosen rows** always have the pale orange. In the theme they are gray while the list has no
  focus.
- **Radio items of a menu** have the same mark as the others: NewGUI does not tell the look which of
  the two an item is.
- **Line between items of a menu** is NewGUI's.
- **Status bars** have no line above them, and no dots in the corner by which one resizes the window.
  Here the frame alone does.
- **Progress bars** without a known end do not move: a look gets no course of time.
- **Bars in the cells of a list** have a pale tone of the accent, since NewGUI writes text over
  them.
- **Switches** have no model in GTK 2: a button that lies in one half of a groove.
- **Links** are blue, violet once visited, and lighter in dark colors. They were not measured.
- **Invalid text field** has a red line, `#B00020`, or `#FF8A8A` in dark colors. The theme has no
  color for it.

## Measuring again {#measuring}

`libhumanlook/tools/measure/` holds what the values were measured with: a container with 113
packages of Ubuntu 8.04, `controls.py`, which shows GTK's controls and windows, `mouse.py`,
which moves the mouse, and the scripts that start them without a screen or a network. The packages
come from Ubuntu's archive of old releases; `SHA256` has the checksum of each. The theme, its engine
and Metacity are under licenses of their own. The repository contains nothing of them.

```sh
cd libhumanlook/tools/measure
docker build -t human-measure .          # downloads the packages
./run.sh ~/measure > ~/measure.txt       # needs Python with Pillow
```

The text shows the parts of the pictures the values were read from, a character for each pixel,
with the colors below; `names.txt` beside the pictures has GTK's names of its colors and the sizes
its controls ask for.
