# libjugendstillook

Jugendstil is an Art Nouveau look for [NewGUI](https://github.com/dirkjink/NewGUI).
Its library and plugin share the ID `jugendstil`. Hand-drawn poppies, leaves and
a dragonfly frame the title. On the right, the half-open poppy minimizes, the
open one maximizes or restores, and the bud closes the window. Ivory and dark
green palettes support a system accent. NewGUI draws the ornaments as vector paths.

![NewGUI Gallery in Jugendstil with the light palette](../docs/images/gallery-jugendstil-light.png)

See [Jugendstil](../docs/looks/jugendstil-look.md) for the dark palette,
the layout of the controls and instructions for using the plugin and library.

## Federant and Federo

The library and plugin embed two original typefaces by Cyreal.
[Federant Regular](https://github.com/google/fonts/tree/main/ofl/federant)
sets the window title and [Federo Regular](https://github.com/google/fonts/tree/main/ofl/federo)
sets the control labels. Both work offline without a desktop installation.
To use the pair for menus, lists, headings and editable text too, call
[with_jugendstil_fonts](../docs/looks/jugendstil-look.md#fonts) when setting up
the text system. The adapter follows the active look.

| Original file | SIL Open Font License 1.1 | SHA-256 |
| --- | --- | --- |
| [Federant-Regular.ttf](data/fonts/Federant-Regular.ttf) | [Federant-OFL.txt](data/fonts/Federant-OFL.txt) | `d40cb09c85114c2b0c9442636412e997d8258b383e1d1a684e7e32b21d07a5c2` |
| [Federo-Regular.ttf](data/fonts/Federo-Regular.ttf) | [Federo-OFL.txt](data/fonts/Federo-OFL.txt) | `5284628c38309ec5046a6bf231e038eaf84c46df03602690607af56cac2b9bc7` |

CMake embeds the unmodified files during configuration and rebuilds when
either changes. It installs both notices in `share/licenses/libjugendstillook/`
alongside the code license.

## Tree view

![Blütenarchiv in the light palette](../docs/images/jugendstil-tree-light.png)

The [flower archive](tests/examples/flower_archive.hpp) builds a working outline
with 28 entries. Add `jugendstillook::example::flower_archive()` to a
NewGUI layout to try the complete example. See the [tree view guide](../docs/looks/jugendstil-look.md#tree)
for custom entries and compact sidebars.

The tree and the scroll bars draw the reusable motifs from
`Jugendstil-TreeView.svg`. The library reads no SVG at runtime. To refresh
the motifs, use the saved Blütenarchiv view with its original group order.

```sh
python3 -B libjugendstillook/tools/import-treeview.py /path/to/Jugendstil-TreeView.svg \
  > libjugendstillook/libjugendstillook/private/jugendstil_tree_art.hpp
```

The importer extracts vector paths for the icons and ornaments. It skips
the SVG's script, font, labels and layout. The item data, current selection
and available space determine the tree on screen.

## Updating the poppy stem

The library and plugin both include the curves from `Window/Klatschmohn.svg`.
To refresh them after editing the original illustration, run the importer
from the repository root with the path to the SVG.

```sh
python3 -B libjugendstillook/tools/import-klatschmohn.py /path/to/Window/Klatschmohn.svg \
  > libjugendstillook/libjugendstillook/private/jugendstil_klatschmohn.hpp
```

The importer understands the path commands, transforms and ellipses used by
this illustration. Keep the SVG group IDs for the individual flowers. When
a flower moves, adjust its target in `jugendstil_poppies.cpp` and check its
position in the window tests. Normal builds need neither Python nor the SVG.
