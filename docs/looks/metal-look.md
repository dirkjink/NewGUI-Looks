# The look Metal

`libmetallook` draws NewGUI's controls and window frames after Metal, the look
programs in Java have when they use Swing and ask for no other, in its colors since
Java 5, the theme Ocean: surfaces that go from light blue over white to a darker light
blue, gray-blue lines, tabs without a corner, and rows of dots in the title bar. Its ID
is `metal`, its display name "Metal". It needs only the core drawing profile
(conformance level C1), so it runs on every backend of NewGUI.

**Typical operating system:** none of its own. Programs in Java have this look on every
system.

![NewGUI's gallery in the look Metal: a file browser with a menu bar, a sidebar, a table and a page of controls](../images/gallery-metal-light.png)

The values below were measured in OpenJDK 25, from the pixels of a small program that
shows Swing's controls, menus and windows, and from the names and values Metal gives
its colors at run time. The code is written from these numbers. It contains no code,
image or font of OpenJDK: the signs are drawn from lines. The name says what the look
was measured from. The look is not made by those who made Java or OpenJDK, and differs
from them [in many places](#differences).

How to see the look in NewGUI's gallery, and why icons of buttons can be
missing with a plugin, is the same as for
[the Yaru look](yaru-look.md#gallery); the target is `libmetallook_plugin`,
the file `ngui-look-metal.so` and the look `metal`.

## Surfaces {#surfaces}

Buttons, check boxes, radio buttons, thumbs and the buttons of a window have the same
surface. It begins a little darker than white, is white after three tenths of the way,
has the first color again after six tenths and ends in light blue.

| State | A button |
| --- | --- |
| At rest | a line of 1 |
| Default button | a line of 2 |
| Under the mouse | the line between two light blue ones |
| Pressed | light blue, with a second line at the left and above |
| On | light blue |
| Disabled | a gray line around the window's color |
| Disabled and on | light blue, with a label in the window's color |

Check boxes and radio buttons have a light blue ring of 2 under the mouse. A menu bar
goes from white to a light gray.

## Colors {#colors}

| Part | Light | Dark |
| --- | --- | --- |
| Windows, menus, disabled controls | `#EEEEEE` | `#2F3439` |
| Lists, text fields | `#FFFFFF` | `#24282D` |
| Text, signs | `#333333` | `#E6E6E6` |
| Disabled text | `#999999` | `#828588` |
| Lines of controls | `#7A8A99` | `#8A9AAA` |
| Light end of a surface, light lines | `#FFFFFF` | `#5A6672` |
| Dark end of a surface, what is pressed or on, tool tips, the line of a group | `#B8CFE5` | `#465564` |
| Chosen item of a menu, focus of buttons and drop-downs | `#A3B8CC` | `#56697C` |
| Chosen row of a list | `#B8CFE5` | `#4A6078` |
| Filled part of progress bars | `#A3B8CC` | `#6C8BAA` |
| Chosen tab and the edge of its page | `#C8DDF2` | `#566371` |
| Window frame, chosen tab's line, thumbs, focus of tabs | `#6382BF` | `#7C9AD6` |
| Window frame without the focus | `#7A8A99` | `#66727E` |

The accent of the system takes the place of light blue in selected rows of lists, the
filled part of progress bars and switches that are on; the text of the rows is dark or
white, whichever can be read. Controls and menus stay as they are. The dark colors are
the look's own.

## Sizes {#sizes}

In pixels with a font of 12 pixels, the size of Metal's own. Sizes of controls follow
the font in use, rounded to whole pixels; lines, arrows, scroll bars and window frames
do not.

| Part | Size |
| --- | --- |
| Button | 25 high; its label 16 from the edge at the sides |
| Focus of a button | a line of 1, 4 from the edge above and below |
| Text field | 20 high, or what the text needs; the last row and column are a white line |
| Drop-down | 24 high; its button 18 wide, with a triangle of 10 × 5 |
| Check box, radio button | 13, the disk 12 |
| Slider | a track of 6; the thumb 15 × 16, with a point |
| Marks of a slider | 4 |
| Progress bar | 14 high |
| Switch | 32 × 16 |
| Tab bar | 25 high; a tab lacks a corner of 6 where it begins |
| Page of a tab view | a line, a white one and, at the tabs, 2 of the chosen tab's color |
| Menu | text 21 from the edge, a box of 10 before it |
| Titles of columns | at least 19 high |
| Handle of a tree's row | a ring of 6 with a tail |
| Scroll bar | 17, of which the last row is a white line; the triangles 4 deep, 3 lines on the thumb |
| Window frame | 4 |
| Title bar | 22, with the line below it |
| Buttons of a window | 16 × 16, 2 apart, 3 from the top and 4 from the side |

## Window frame {#frame}

The frame has four lines: blue, dark gray, light blue and blue. The two in the middle
begin 14 pixels from the corners, the light one a pixel later. The title is at the
left, in bold letters; between it and the buttons are rows of dots, white and blue. At
the right end are the buttons that minimize, maximize and close. Their signs are a box
with an arrow into it, a box with an arrow out of it and a box with a cross; pressed,
the box becomes darker. What would do nothing is left out; floating windows have the
button that closes alone. Without the focus the frame is gray and the title bar has the
window's color; the buttons stay as they are. The frame resizes the window, by the
corner within 16 pixels of it. Dialogs without a title bar have the frame, other
windows without one a line.

## Fonts {#fonts}

The look shows the interface font and the fixed-width font of the desktop's
settings; labels of buttons, titles of groups and of windows are bold. The font Java
brings or chooses is not used. How a program or the user switches fonts is
described for [the Adwaita look](adwaita-look.md#fonts).

## Differences from the original {#differences}

- **The source:** only OpenJDK 25 with the fonts DejaVu was measured. The older theme of
  Metal, Steel, is not part of the look.
- **Surfaces:** in OpenJDK the surface of a slider's thumb has five colors. NewGUI's
  gradients have four at most, so the thumb goes straight from white to its end.
- **Bold labels:** in Metal those of check boxes, radio buttons, menus and all others are
  bold too. NewGUI asks the look for the font of buttons, groups and columns only.
- **Focus of a button** is a line around the room of its label. In Metal it is around the
  label itself, however long that is.
- **Focus of other controls:** check boxes and radio buttons have a blue line inside
  their box, sliders a blue line around the thumb and text fields a blue line. In Metal
  it is a line around the label of the first two, sliders show none, and text fields only
  the text cursor.
- **Spinners** have their buttons side by side, with NewGUI's signs. In Metal they are
  above each other, with triangles.
- **Sliders:** the part before the value is filled only if the program gives a color for
  it. Marks are 4 long, right at the thumb; in Metal large ones are 6 long, and all stand 4
  pixels away.
- **Tabs** stay in one row. Metal puts those that do not fit in further rows.
- **Lists and text views** lack the white line that Metal draws outside their frame at the
  right and below.
- **Titles of columns** turn light blue when pressed. In Metal they do not change.
- **Trees** show no lines between the rows.
- **Tool bars** have the window's color, and no dots to move them by. Metal draws the
  gradient of the menu bar.
- **Window's menu:** Metal has a button for it at the left end of the title bar. NewGUI
  knows none.
- **Dialogs** for errors, questions and warnings have frames in other colors in Metal.
  NewGUI does not tell the look of which kind a dialog is.
- **Line between items of a menu** is NewGUI's.
- **Radio items of a menu** have a box with a check mark like the others: NewGUI does not
  tell the look which of the two an item is.
- **Dark variant:** the colors are the look's own.
- **Switches, check boxes between on and off, flat buttons** have no model in Metal: a
  trough with a button in it, a bar in the box, a button only under the mouse.
- **Invalid text field** has a red line, `#B00020`; **links** are blue, `#2A4B9B`, and
  purple once visited. Metal has no colors for them.

## Measuring again {#measuring}

`libmetallook/tools/measure/` holds what the values were measured with: a container with
OpenJDK, `Controls.java`, which shows the controls and windows of Metal, and the scripts
that start it without a screen or a network and take its pictures. OpenJDK is a package
of Ubuntu, under the GNU General Public License with the Classpath Exception. The
repository contains nothing of it.

```sh
cd libmetallook/tools/measure
docker build -t metal-measure .        # one to two minutes
./run.sh ~/measure > ~/measure.txt     # needs Python with Pillow
```

It takes less than a minute. The text shows the parts of the pictures the values were
read from, a character for each pixel, with the colors below; `names.txt` beside the
pictures has the sizes the controls ask for and Metal's names of its colors.
