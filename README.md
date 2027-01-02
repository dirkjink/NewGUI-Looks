# NewGUI-Looks

<!-- main is checked at night, so a new commit has no result until then.
     The build badge shows the required check "Build" on main, not the
     workflow: that also fails for a job on which "Build" does not depend,
     such as the dependency scan, or a macOS job that gets no runner in a
     project that has one and lets "Build" only warn about it (build.yml). -->
[![Build](https://img.shields.io/github/check-runs/dirkjink/NewGUI-Looks/main?nameFilter=Build&label=Build)](https://github.com/dirkjink/NewGUI-Looks/actions/workflows/build.yml?query=branch%3Amain)
[![CodeQL](https://github.com/dirkjink/NewGUI-Looks/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/dirkjink/NewGUI-Looks/actions/workflows/codeql.yml)
[![Docs](https://github.com/dirkjink/NewGUI-Looks/actions/workflows/docs.yml/badge.svg?branch=main)](https://dirkjink.github.io/NewGUI-Looks/)
[![Coverage](https://dirkjink.github.io/NewGUI-Looks/coverage/badge.svg)](https://dirkjink.github.io/NewGUI-Looks/coverage/)
[![OpenSSF Scorecard](https://api.scorecard.dev/projects/github.com/dirkjink/NewGUI-Looks/badge)](https://scorecard.dev/viewer/?uri=github.com/dirkjink/NewGUI-Looks)
[![License](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![C++](https://img.shields.io/badge/C%2B%2B-23-00599C?logo=cplusplus&logoColor=white)](https://en.cppreference.com/w/cpp/23)

Looks for [NewGUI](https://github.com/dirkjink/NewGUI): the drawing of its
controls, its colors and its window frames, as libraries to link and as
plugins to load.

## The looks

The 63 looks are grouped by what they look like. Below the tables they are listed
once more [by origin](#by-origin) and [by time](#by-time).

### Flat and modern

Plain surfaces, hardly any lines, round corners and one accent color: the
desktops of today and the themes like them.

| Look | ID | Package | What it is | Typical operating system |
| --- | --- | --- | --- | --- |
| [Yaru](docs/looks/yaru-look.md) | `yaru` | `libyarulook` | the look of the Ubuntu desktop (GTK 4, Ubuntu 24.04), light and dark, with any accent color | Ubuntu, since 18.10 |
| [Adwaita](docs/looks/adwaita-look.md) | `adwaita` | `libadwaitalook` | the look of the GNOME desktop (GTK 4 with libadwaita 1.8), light and dark, with any accent color | Fedora Workstation and other Linux distributions with an unchanged GNOME |
| [Breeze](docs/looks/breeze-look.md) | `breeze` | `libbreezelook` | the look of the KDE Plasma desktop (Breeze 6.7), light and dark, with any accent color | KDE neon, Kubuntu and other Linux distributions with KDE Plasma |
| [Mint-Y](docs/looks/mint-look.md) | `mint` | `libmintlook` | the look of Linux Mint's Cinnamon desktop (Mint-Y 2.2), light and dark, with any accent color | Linux Mint |
| [elementary](docs/looks/elementary-look.md) | `elementary` | `libelementarylook` | the look of elementary OS (stylesheet 8.2), light and dark, with any accent color | elementary OS |
| [COSMIC](docs/looks/cosmic-look.md) | `cosmic` | `libcosmiclook` | the look of System76's COSMIC desktop (COSMIC 1.11), light and dark, with any accent color | Pop!_OS, since 24.04 |
| [Deepin](docs/looks/deepin-look.md) | `deepin` | `libdeepinlook` | the look of the Deepin desktop (DTK 6.7), light and dark, with any accent color | deepin |
| [UKUI](docs/looks/ukui-look.md) | `ukui` | `libukuilook` | the look of the UKUI desktop of Ubuntu Kylin and openKylin (theme 4.20), light and dark, with any accent color | Ubuntu Kylin and openKylin |
| [Enlightenment](docs/looks/enlightenment-look.md) | `enlightenment` | `libenlightenmentlook` | the flat look of the Enlightenment desktop (0.27), light and dark, with any accent color | AV Linux, since 25; otherwise a desktop to install on any Linux |
| [Arc](docs/looks/arc-look.md) | `arc` | `libarclook` | the look of the theme Arc (20221218), light and dark, with any accent color | Ubuntu Budgie, in a variant of its own; otherwise a theme to install on any Linux |
| [Materia](docs/looks/materia-look.md) | `materia` | `libmaterialook` | the look of the theme Materia (20210322), light and dark, with any accent color | Solus with GNOME, since 4.3; otherwise a theme to install on any Linux |
| [Numix](docs/looks/numix-look.md) | `numix` | `libnumixlook` | the look of the theme Numix (2.6.7), light and dark, with any accent color | Antergos (discontinued), in the variant Numix Frost; otherwise a theme to install on any Linux |

### Soft gradients and gloss

Surfaces that are softly shaded or shine, with round corners and thin lines.

| Look | ID | Package | What it is | Typical operating system |
| --- | --- | --- | --- | --- |
| [Greybird](docs/looks/greybird-look.md) | `greybird` | `libgreybirdlook` | the look of the Xfce desktop in Xubuntu (Greybird 3.23), light and dark, with any accent color | Xubuntu |
| [Menta](docs/looks/menta-look.md) | `menta` | `libmentalook` | the gray and green look Menta (3.22) of the MATE desktop, light, with any accent color | Linux distributions with an unchanged MATE, whose default theme it is |
| [Ambiance](docs/looks/ambiance-look.md) | `ambiance` | `libambiancelook` | the look of Ubuntu's former theme Ambiance (24.04): light with dark bars and menus, with any accent color | Ubuntu, from 10.04 to 18.04 |
| [Clearlooks](docs/looks/clearlooks-look.md) | `clearlooks` | `libclearlookslook` | the look of the former default theme of GNOME 2 (Clearlooks-Phenix 7.0), light, with any accent color | Linux distributions with GNOME 2, such as Fedora Core 5 |
| [Human](docs/looks/human-look.md) | `human` | `libhumanlook` | the default look of Ubuntu, measured in Ubuntu 8.04: warm gray controls that shine like glass, orange where the mouse is and in marks and progress bars, a brown title bar with round corners, light and dark, with any accent color | Ubuntu, 2006 to 2010 |
| [Oxygen](docs/looks/oxygen-look.md) | `oxygen` | `liboxygenlook` | KDE Plasma 4's Oxygen: raised and sunk soft gray surfaces with a glow, light and dark, any accent | Linux distributions with KDE Plasma 4, such as Kubuntu, openSUSE and Fedora KDE |
| [QtCurve](docs/looks/qtcurve-look.md) | `qtcurve` | `libqtcurvelook` | the look of the KDE style QtCurve with the settings it comes with, measured in Debian 7: round boxes with soft gradients, a glow in the accent around what is under the mouse, arrows without boxes, and its own window frames, light and dark, with any accent color | Linux with KDE 4 and the style QtCurve chosen |
| [Fusion](docs/looks/fusion-look.md) | `fusion` | `libfusionlook` | Qt's platform-independent style, measured in Qt 6, light and dark, with any accent color | none of its own: programs made with Qt on every system |
| [Plastik](docs/looks/plastik-look.md) | `plastik` | `libplastiklook` | a style of KDE 3 and the default of KDE 3.5, measured in it: soft gradients, crosses as check marks, light and dark | Linux and the BSDs with KDE 3 |
| [Keramik](docs/looks/keramik-look.md) | `keramik` | `libkeramiklook` | a style of KDE 3, measured in KDE 3.5: glossy, raised controls like glazed clay, a title in a bubble that rises above the window, light and dark | Linux and the BSDs with KDE 3 |
| [Bluecurve](docs/looks/bluecurve-look.md) | `bluecurve` | `libbluecurvelook` | the look of Red Hat's theme Bluecurve, measured in Fedora Core 3: gray controls with white edges, slanting strokes on thumbs, a striped title bar, light and dark, with any accent color | Red Hat Linux 8 and 9 and the first releases of Fedora Core |
| [Xfce](docs/looks/xfce-look.md) | `xfce` | `libxfcelook` | the look of Xfce 4.0, measured in Debian 3.1: warm gray controls with a gradient that gets lighter downwards, a violet blue under the mouse, a tab for the title and colored corners at the window, light and dark, with any accent color | Linux with Xfce 4.0 |
| [Metal](docs/looks/metal-look.md) | `metal` | `libmetallook` | the look of Java's Swing in its theme Ocean, measured in OpenJDK, light and dark, with any accent color | none of its own: programs in Java on every system |
| [Nimbus](docs/looks/nimbus-look.md) | `nimbus` | `libnimbuslook` | the look Nimbus of Java, measured in OpenJDK 25: glossy light gray controls with round corners, blue for what is chosen, orange progress bars, orange, green and red window buttons, light and dark, with any accent color | OpenSolaris and Solaris 11, whose desktop had the theme of this name; Java programs on every system |

### Plain gray with fine lines

Light gray surfaces with hardly a gradient, each in one or two thin lines:
themes of the time of GTK 2.

| Look | ID | Package | What it is | Typical operating system |
| --- | --- | --- | --- | --- |
| [Raleigh](docs/looks/raleigh-look.md) | `raleigh` | `libraleighlook` | the look of GTK 2 without any theme, measured in Debian 3.1: flat warm gray boxes with white and black edges, a sunk groove around everything that moves, and window frames after Metacity's default theme, light and dark, with any accent color | Linux with GTK 2 and no theme chosen |
| [Industrial](docs/looks/industrial-look.md) | `industrial` | `libindustriallook` | the look of Ximian's theme Industrial, measured in Debian 3.1: flat, nearly white controls with a fine gray line, dotted grips, white progress bars, a steel blue title bar, light and dark, with any accent color | Linux with Ximian Desktop 2 |
| [Mist](docs/looks/mist-look.md) | `mist` | `libmistlook` | the look of the GTK theme Mist by Ximian, measured in Debian 3.1: flat light gray controls with one thin line around them, a small square as the mark of check boxes, and a plain title bar in a slate blue with edges of light and shade, light and dark, with any accent color | Linux with GNOME 2, which came with it as one of its themes |
| [ThinIce](docs/looks/thinice-look.md) | `thinice` | `libthinicelook` | the look of the GTK theme ThinIce, measured in Debian 3.1: flat controls in a cool gray with thin edges of light and shade, slanted handles with two slashes on sliders and scroll bars, a blue corner on the default button, and a striped title in the accent, light and dark, with any accent color | Linux with GNOME, where one could choose it as a theme |
| [Glider](docs/looks/glider-look.md) | `glider` | `libgliderlook` | the theme Glider of GNOME 2.8, measured in Debian 3.1: light gray controls with a soft gradient and fine edges, a steel blue for what is chosen, for the focus and for the title bar, light and dark, with any accent color instead of the blue | Linux and BSD with GNOME 2 |

### Raised edges of light and shade

Gray surfaces that stand out or are sunken, with a light line on one side and a
dark one on the other.

| Look | ID | Package | What it is | Typical operating system |
| --- | --- | --- | --- | --- |
| [Motif](docs/looks/motif-look.md) | `motif` | `libmotiflook` | the look of the Common Desktop Environment (CDE) with Motif 2.3 and its window manager mwm, light, with any accent color | commercial Unix with CDE: Solaris, HP-UX and AIX |
| [NeXTSTEP](docs/looks/nextstep-look.md) | `nextstep` | `libnextsteplook` | the look of NeXTSTEP, as GNUstep 0.32 and Window Maker 0.96 carry it on: four grays, and an accent color for title and progress bars | NeXTSTEP and its successor OPENSTEP |
| [Window Maker](docs/looks/windowmaker-look.md) | `windowmaker` | `libwindowmakerlook` | the look of the window manager Window Maker in Debian's colors, measured in Debian 3.1: controls of its library WINGs in a cool gray with white, dark and black edges, white for what is pressed or chosen, dimples on handles, menus from sand to white, and a dark red title bar with a bar below the window that resizes it, light and dark, with any accent color | Linux and BSD with the window manager Window Maker instead of a desktop |
| [Windows Classic](docs/looks/windows-classic-look.md) | `windows-classic` | `libwindowsclassiclook` | the look of Windows before Windows XP, in the colors of Windows 2000, measured in Wine 10.0, light and dark, with any accent color | Windows 95, 98, Me, NT 4.0 and 2000 |
| [OS/2 Warp](docs/looks/os2-warp-look.md) | `os2-warp` | `libos2warplook` | the look of OS/2 Warp 4, measured in the system itself, light and dark, with any accent color | OS/2 Warp 4; eComStation and ArcaOS come from it |
| [OPEN LOOK](docs/looks/open-look-look.md) | `open-look` | `libopenlooklook` | the look of Sun's OpenWindows, measured with XView and olwm, light and dark, with any accent color | SunOS and early Solaris with OpenWindows |
| [RISC OS](docs/looks/risc-os-look.md) | `risc-os` | `libriscoslook` | the look of RISC OS 5, measured in RISC OS 5.30, light and dark, with any accent color | RISC OS, on Acorn's computers and today on the Raspberry Pi |
| [Workbench](docs/looks/workbench-look.md) | `workbench` | `libworkbenchlook` | the look of the Amiga's desktop since AmigaOS 2, measured in AROS, its free rebuild, light and dark, with any accent color | AmigaOS 2 and 3, on Commodore's Amiga computers |
| [KDE 1](docs/looks/kde1-look.md) | `kde1` | `libkde1look` | the first KDE as it started: gray controls with edges of light and shade, what is chosen in navy, and a title in a sunken box that goes over from navy to black, light and dark, with any accent color | Linux with KDE 1, such as Red Hat Linux 6 |
| [KDE 2](docs/looks/kde2-look.md) | `kde2` | `libkde2look` | the default look of KDE 2, measured in Debian 3.0: gray controls with a gradient and dark edges, grooves in everything that moves, square buttons in the frame and a pattern of dots after the title, light and dark, with any accent color | Linux with KDE 2 |
| [IceWM](docs/looks/icewm-look.md) | `icewm` | `libicewmlook` | the look of the window manager IceWM in its theme icedesert, measured in Debian 3.1: the controls of the window manager itself in a warm gray, scroll bars and what is chosen in tan with black outer edges, focus as dots, and a title bar from white to sand with boxed signs, light and dark, with any accent color | Linux and BSD with the window manager IceWM instead of a desktop |
| [SerenityOS](docs/looks/serenityos-look.md) | `serenityos` | `libserenityoslook` | the look of SerenityOS, measured in it: gray controls with edges of light and shade, a striped brown title bar, white menus, soft shadows, light and dark, with any accent color | SerenityOS |
| [Syllable](docs/looks/syllable-look.md) | `syllable` | `libsyllablelook` | the free system Syllable Desktop 0.6.7 and its window frame Blue: light gray controls with white and dark edges, a green line around what has the focus, menus in a bright blue and a blue title bar with three wide buttons, light and dark, with any accent color instead of the blue | Syllable Desktop, the successor of AtheOS |

### Black lines on white

Flat boxes in thin black lines, without shading; what is chosen is black or in a
pale color.

| Look | ID | Package | What it is | Typical operating system |
| --- | --- | --- | --- | --- |
| [Athena](docs/looks/athena-look.md) | `athena` | `libathenalook` | the look of the Athena widgets of X11 (libXaw 1.0.16) with the window manager twm: black on white and white on black, with an accent color for title bars | classic X11 on any Unix, such as the BSDs |
| [fvwm](docs/looks/fvwm-look.md) | `fvwm` | `libfvwmlook` | the look of OpenBSD's X11: the window frames of its fvwm 2.2.5 around the controls of Athena, light and dark, with an accent color for the active window | OpenBSD |
| [ctwm](docs/looks/ctwm-look.md) | `ctwm` | `libctwmlook` | the look of NetBSD's X11: the window frames of its ctwm 4.1.0 around the controls of Athena, light and dark, with an accent color for the active window | NetBSD |
| [GEM](docs/looks/gem-look.md) | `gem` | `libgemlook` | the black and white look of the Atari ST's desktop, measured in EmuTOS, the free rebuild of its system, light and dark, with any accent color | TOS, on Atari's ST computers |
| [Plan 9](docs/looks/plan9-look.md) | `plan9` | `libplan9look` | the look of Plan 9's window system rio and its editor Acme, measured in 9front: flat boxes, pale blue bars, pale yellow lists, green menus, light and dark, with any accent color | Plan 9 from Bell Labs and its successor 9front |

### Strong gradients in dark lines

Title bars, buttons and what is chosen in a clear gradient: themes of window
managers.

| Look | ID | Package | What it is | Typical operating system |
| --- | --- | --- | --- | --- |
| [Fluxbox](docs/looks/fluxbox-look.md) | `fluxbox` | `libfluxboxlook` | the look of the window manager Fluxbox in its style Meta, measured in Debian 3.1: surfaces from light to darker gray in black lines, blue for what is active, chosen or on, slate for what is pressed, and blue title bars with a narrow bar below the window that resizes it, light and dark, with any accent color | Linux and BSD with the window manager Fluxbox instead of a desktop |
| [Openbox](docs/looks/openbox-look.md) | `openbox` | `libopenboxlook` | the look of the window manager Openbox 3.2 in its theme TheBear, measured in Debian 3.1: blue title bars that get darker downwards with white signs and a shadowed title, light gray raised controls and menus, blue for what is chosen or on, light and dark, with any accent color | Linux and BSD with the window manager Openbox instead of a desktop |
| [Waimea](docs/looks/waimea-look.md) | `waimea` | `libwaimealook` | the look of the window manager Waimea 0.4 in its default style, measured in Debian 3.1: title bars and buttons with a gradient from the upper right to the lower left, a green edge below with golden grips, golden handles for all that is dragged, translucent menus, light and dark, with any accent color | Linux and BSD with the window manager Waimea instead of a desktop |
| [AfterStep](docs/looks/afterstep-look.md) | `afterstep` | `libaftersteplook` | the look of the window manager AfterStep 2.0, measured in Debian 3.1: blue menus and buttons that get lighter from left to right, brown for what is active, chosen or pressed, and title bars that get lighter towards the lower right corner, with the title beside the buttons and a narrow bar below the window, light and dark, with any accent color | Linux and BSD with the window manager AfterStep instead of a desktop |
| [Enlightenment 0.16](docs/looks/enlightenment16-look.md) | `enlightenment16` | `libenlightenment16look` | the look of the window manager Enlightenment 0.16 in its theme Winter, measured in Debian 3.1: fine dark lines with cut corners, light surfaces that turn blue under the mouse and are lit from below when pressed, and blue title bars with round corners, three round buttons and a narrow bar below the window, light and dark, with any accent color | Linux and BSD with the window manager Enlightenment 0.16 instead of a desktop |
| [Sawfish](docs/looks/sawfish-look.md) | `sawfish` | `libsawfishlook` | the look of the window manager Sawfish 1.3 in its theme microGUI, measured in Debian 3.1: silver title bars, buttons and handles that get darker downwards, a blue field behind the title that ends in arcs, and round dark buttons with yellow signs, light and dark, with any accent color | Linux and BSD with the window manager Sawfish instead of a desktop |
| [Oroborus](docs/looks/oroborus-look.md) | `oroborus` | `liboroboruslook` | the look of the window manager Oroborus 2.0 in its theme pillage, measured in Debian 3.1: silver title bars, buttons and handles, a blue field with round ends behind the title, round buttons that turn blue when pressed, the same for what is chosen or on, light and dark, with any accent color | Linux and BSD with the window manager Oroborus instead of a desktop |
| [Esco](docs/looks/esco-look.md) | `esco` | `libescolook` | the theme Esco of the window manager Metacity 2.8, measured in Debian 3.1: a frame in the accent with a light and a dark edge, a title on a white tab with a slanted side, buttons that rise under the mouse, the same tabs and gradients in the controls, light and dark, with any accent color | Linux and BSD with GNOME 2, whose window manager Metacity is |

### Pictures and materials

Metal, glass, sand and stripes: themes that imitate a material or show a
picture.

| Look | ID | Package | What it is | Typical operating system |
| --- | --- | --- | --- | --- |
| [Crux](docs/looks/crux-look.md) | `crux` | `libcruxlook` | the look of Eazel, the makers of Nautilus, for GNOME: brushed metal in black lines, scroll bar thumbs, sliders and progress bars in a blue-green, and a title bar whose color breaks into little squares, light and dark, with any accent color | Linux with GNOME 1.4 and Nautilus, about 2001 |
| [Ocean Dream](docs/looks/ocean-dream-look.md) | `ocean-dream` | `liboceandreamlook` | the theme Ocean Dream of GNOME 2.8, measured in Debian 3.1: a title bar with a beach, on which waves run up from a blue sea, controls in the color of sand with fine lines and missing corners, light and dark, with any accent color instead of the blue | Linux and BSD with GNOME 2 |
| [AgingGorilla](docs/looks/aginggorilla-look.md) | `aginggorilla` | `libaginggorillalook` | the theme AgingGorilla of the window manager Metacity 2.8, measured in Debian 3.1: a border in black and gray, striped slate behind the title, round golden buttons that hang down from the bar, the same stripes and gold in the controls, light and dark, with any accent color instead of the gold | Linux and BSD with GNOME 2, whose window manager Metacity is |
| [Smokey](docs/looks/smokey-look.md) | `smokey` | `libsmokeylook` | the theme Smokey Blue of GNOME 2.8, measured in Debian 3.1: a title bar in smoky blue with slanted streaks of light, window buttons of round glass, controls like smoked glass in gray that turn blue under the mouse, fine stripes, light and dark, with any accent color instead of the blue | Linux and BSD with GNOME 2 |
| [Grand Canyon](docs/looks/grand-canyon-look.md) | `grand-canyon` | `libgrandcanyonlook` | the theme Grand Canyon of GNOME 2.8, measured in Debian 3.1: round sand-colored surfaces with a spot of light in their corner, a dusty rose for what is under the mouse, on or chosen, and a title bar of rose glass with streaks of light, light and dark, with any accent color instead of the rose | Linux and BSD with GNOME 2 |

### Art Nouveau

| Look | ID | Package | What it is | Typical operating system |
| --- | --- | --- | --- | --- |
| [Jugendstil](docs/looks/jugendstil-look.md) | `jugendstil` | `libjugendstillook` | an original design with Federant titles, Federo labels, poppies, curling leaves and gold lines on ivory or deep green, with any accent color | Any system running NewGUI |

### By origin

Where the look was at home, or who made it.

| Origin | Looks |
| --- | --- |
| GNOME and GTK | [Adwaita](docs/looks/adwaita-look.md), [Clearlooks](docs/looks/clearlooks-look.md), [Raleigh](docs/looks/raleigh-look.md), [Industrial](docs/looks/industrial-look.md), [Mist](docs/looks/mist-look.md), [ThinIce](docs/looks/thinice-look.md), [Crux](docs/looks/crux-look.md), [Glider](docs/looks/glider-look.md), [Ocean Dream](docs/looks/ocean-dream-look.md), [Smokey](docs/looks/smokey-look.md), [Grand Canyon](docs/looks/grand-canyon-look.md), [Esco](docs/looks/esco-look.md), [AgingGorilla](docs/looks/aginggorilla-look.md) |
| KDE and Qt | [Breeze](docs/looks/breeze-look.md), [Oxygen](docs/looks/oxygen-look.md), [QtCurve](docs/looks/qtcurve-look.md), [Plastik](docs/looks/plastik-look.md), [Keramik](docs/looks/keramik-look.md), [KDE 2](docs/looks/kde2-look.md), [KDE 1](docs/looks/kde1-look.md), [Fusion](docs/looks/fusion-look.md) |
| Other desktops of Linux | [elementary](docs/looks/elementary-look.md), [COSMIC](docs/looks/cosmic-look.md), [Greybird](docs/looks/greybird-look.md), [Xfce](docs/looks/xfce-look.md), [Deepin](docs/looks/deepin-look.md), [UKUI](docs/looks/ukui-look.md), [Menta](docs/looks/menta-look.md), [Enlightenment](docs/looks/enlightenment-look.md) |
| Linux distributions | [Yaru](docs/looks/yaru-look.md), [Ambiance](docs/looks/ambiance-look.md), [Human](docs/looks/human-look.md), [Mint-Y](docs/looks/mint-look.md), [Bluecurve](docs/looks/bluecurve-look.md) |
| Themes for any desktop | [Arc](docs/looks/arc-look.md), [Materia](docs/looks/materia-look.md), [Numix](docs/looks/numix-look.md) |
| Window managers | [fvwm](docs/looks/fvwm-look.md), [ctwm](docs/looks/ctwm-look.md), [IceWM](docs/looks/icewm-look.md), [Window Maker](docs/looks/windowmaker-look.md), [Fluxbox](docs/looks/fluxbox-look.md), [Enlightenment 0.16](docs/looks/enlightenment16-look.md), [AfterStep](docs/looks/afterstep-look.md), [Sawfish](docs/looks/sawfish-look.md), [Openbox](docs/looks/openbox-look.md), [Oroborus](docs/looks/oroborus-look.md), [Waimea](docs/looks/waimea-look.md) |
| X11 and commercial Unix | [Athena](docs/looks/athena-look.md), [Motif](docs/looks/motif-look.md), [OPEN LOOK](docs/looks/open-look-look.md) |
| Operating systems of their own | [NeXTSTEP](docs/looks/nextstep-look.md), [Windows Classic](docs/looks/windows-classic-look.md), [OS/2 Warp](docs/looks/os2-warp-look.md), [RISC OS](docs/looks/risc-os-look.md), [Workbench](docs/looks/workbench-look.md), [GEM](docs/looks/gem-look.md), [Plan 9](docs/looks/plan9-look.md), [SerenityOS](docs/looks/serenityos-look.md), [Syllable](docs/looks/syllable-look.md) |
| Java | [Metal](docs/looks/metal-look.md), [Nimbus](docs/looks/nimbus-look.md) |
| Original to NewGUI | [Jugendstil](docs/looks/jugendstil-look.md) |

### By time

When the look was typical, by the version that was measured. Some of the older
window managers and themes are still available today.

| Time | Looks |
| --- | --- |
| Current: the look of a system, desktop or toolkit of today | [Yaru](docs/looks/yaru-look.md), [Adwaita](docs/looks/adwaita-look.md), [Breeze](docs/looks/breeze-look.md), [Mint-Y](docs/looks/mint-look.md), [elementary](docs/looks/elementary-look.md), [COSMIC](docs/looks/cosmic-look.md), [Greybird](docs/looks/greybird-look.md), [Deepin](docs/looks/deepin-look.md), [UKUI](docs/looks/ukui-look.md), [Menta](docs/looks/menta-look.md), [Enlightenment](docs/looks/enlightenment-look.md), [fvwm](docs/looks/fvwm-look.md), [ctwm](docs/looks/ctwm-look.md), [RISC OS](docs/looks/risc-os-look.md), [Plan 9](docs/looks/plan9-look.md), [SerenityOS](docs/looks/serenityos-look.md), [Fusion](docs/looks/fusion-look.md), [Metal](docs/looks/metal-look.md), [Nimbus](docs/looks/nimbus-look.md) |
| The 2010s | [Ambiance](docs/looks/ambiance-look.md), [Oxygen](docs/looks/oxygen-look.md), [QtCurve](docs/looks/qtcurve-look.md), [Arc](docs/looks/arc-look.md), [Materia](docs/looks/materia-look.md), [Numix](docs/looks/numix-look.md) |
| The 2000s | [Clearlooks](docs/looks/clearlooks-look.md), [Human](docs/looks/human-look.md), [Raleigh](docs/looks/raleigh-look.md), [Industrial](docs/looks/industrial-look.md), [Mist](docs/looks/mist-look.md), [ThinIce](docs/looks/thinice-look.md), [Crux](docs/looks/crux-look.md), [Glider](docs/looks/glider-look.md), [Ocean Dream](docs/looks/ocean-dream-look.md), [Smokey](docs/looks/smokey-look.md), [Grand Canyon](docs/looks/grand-canyon-look.md), [Esco](docs/looks/esco-look.md), [AgingGorilla](docs/looks/aginggorilla-look.md), [Bluecurve](docs/looks/bluecurve-look.md), [Plastik](docs/looks/plastik-look.md), [Keramik](docs/looks/keramik-look.md), [KDE 2](docs/looks/kde2-look.md), [Xfce](docs/looks/xfce-look.md), [IceWM](docs/looks/icewm-look.md), [Window Maker](docs/looks/windowmaker-look.md), [Fluxbox](docs/looks/fluxbox-look.md), [Enlightenment 0.16](docs/looks/enlightenment16-look.md), [AfterStep](docs/looks/afterstep-look.md), [Sawfish](docs/looks/sawfish-look.md), [Openbox](docs/looks/openbox-look.md), [Oroborus](docs/looks/oroborus-look.md), [Waimea](docs/looks/waimea-look.md), [Syllable](docs/looks/syllable-look.md) |
| The 1990s and before | [KDE 1](docs/looks/kde1-look.md), [Windows Classic](docs/looks/windows-classic-look.md), [OS/2 Warp](docs/looks/os2-warp-look.md), [Workbench](docs/looks/workbench-look.md), [NeXTSTEP](docs/looks/nextstep-look.md), [Motif](docs/looks/motif-look.md), [OPEN LOOK](docs/looks/open-look-look.md), [Athena](docs/looks/athena-look.md), [GEM](docs/looks/gem-look.md) |
| Contemporary design for NewGUI | [Jugendstil](docs/looks/jugendstil-look.md) |

All looks are original code. For looks based on existing themes, the page of
each look describes the measurements and names the license of the theme.
Those looks contain no part of the themes or toolkits. Jugendstil was designed
for NewGUI.

## Using a look

Without changing the application, as a plugin (it must be built with the same
compiler and NewGUI version as the application, and both must use NewGUI as a
shared library, or [icons on buttons are missing](docs/looks/yaru-look.md#plugin-icons)
and [Jugendstil ignores the system font setting](docs/looks/jugendstil-look.md#fonts)):

```sh
NGUI_LOOK_PATH=<directory of ngui-look-yaru.so> NGUI_CONTROL_LOOK=yaru NGUI_WINDOW_FRAMES=look <application>
```

The window frames can come from another look than the controls, if both are
there. This draws the controls as Yaru and the frames in the shape of Motif's.
The colors of the frames remain Yaru's, because an application has one palette,
that of the look of its controls:

```sh
NGUI_LOOK_PATH=<directory of both plugins> NGUI_CONTROL_LOOK=yaru NGUI_WINDOW_FRAMES=look:motif <application>
```

In code that is `Application::set_window_frames(WindowFrames::look, "motif")`.
If no look with that ID is registered, each window has the frame of its own look.

![Six windows with a button and a check box. Above: the look Yaru with its own frame, the look Motif with its own frame, and the look Yaru with the frame of Motif in Yaru's colors. Below: the look Motif with the frame of Yaru in Motif's colors, the look Yaru with its own frame since the look named for the frame is unknown, and the look Yaru with the frame of Motif chosen in code](docs/images/frames-of-another-look.png)

Linked into the application:

```cmake
find_package(libyarulook 0.1 CONFIG REQUIRED)
target_link_libraries(app PRIVATE yarulook::yarulook)
```

```cpp
#include <libyarulook/yaru_look.hpp>

yarulook::register_yaru_look(ngui::look::LookRegistry::get_default());
```

### Building only the looks you need

Three options of the workspace leave out what an application does not need, such
as in the recipe of a package manager:

| Option | Default | Meaning |
| --- | --- | --- |
| `NEWGUI_LOOKS` | `all` | the looks to build, such as `fluxbox;breeze`; ctwm and fvwm bring Athena, whose controls they have |
| `NEWGUI_LOOKS_INSTALLED_NEWGUI` | `OFF` | find an installed NewGUI instead of building the submodule `external/NewGUI` |
| `NEWGUI_LOOKS_BUILD_PLUGINS` | `ON` | build each look as a plugin too, not only as a library |

This installs Fluxbox and Breeze next to a NewGUI in `<prefix>`, which needs
neither its test kit nor Skia:

```sh
cmake -B build/looks -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=<prefix> \
  -DNEWGUI_LOOKS="fluxbox;breeze" -DNEWGUI_LOOKS_INSTALLED_NEWGUI=ON \
  -DNEWGUI_LOOKS_BUILD_PLUGINS=OFF -DBUILD_TESTING=OFF -DLIBLOOKCOMMON_BUILD_TEST_LIBRARIES=OFF
cmake --build build/looks
cmake --install build/looks --prefix <prefix>
```

There is no vcpkg port yet; it needs one for NewGUI first.

## Layout

The workspace follows the P1204R0 layout (Canonical Project Structure): each
look is a package that builds, tests and installs on its own.

```
NewGUI-Looks/
├── CMakeLists.txt            # adds NewGUI, then the packages
├── CMakePresets.json         # includes the policy; presets docs and fuzz with the packages' options
├── CMakePresets.policy.json  # build policy: warnings, -Werror, static/shared, tidy, asan
├── vcpkg.json                # vcpkg manifest: the ports of the tests (feature "tests")
├── vcpkg-configuration.json  # vcpkg registry, pinned to the commit NewGUI uses
├── docs/                     # the documentation: the looks and the dependencies
├── external/NewGUI/          # NewGUI, a git submodule
├── liblookcommon/            # what the looks share: drawing, base classes, fuzz drivers, test helpers
├── libadwaitalook/           # the Adwaita look: library and plugin
├── libbreezelook/            # the Breeze look: library and plugin
├── libmintlook/              # the Mint-Y look: library and plugin
├── libcosmiclook/            # the COSMIC look: library and plugin
├── libgreybirdlook/          # the look Greybird: library and plugin
├── libdeepinlook/            # the look Deepin: library and plugin
├── libukuilook/              # the look UKUI: library and plugin
├── libmentalook/             # the look Menta: library and plugin
├── libjugendstillook/        # the Jugendstil library and plugin
├── libenlightenmentlook/     # the look Enlightenment: library and plugin
├── libarclook/               # the look Arc: library and plugin
├── libmaterialook/           # the look Materia: library and plugin
├── libnumixlook/             # the look Numix: library and plugin
├── libambiancelook/          # the look Ambiance: library and plugin
├── libclearlookslook/        # the look Clearlooks: library and plugin
├── liboxygenlook/            # the look Oxygen: library and plugin
├── libmotiflook/             # the look Motif: library and plugin
├── libnextsteplook/          # the look NeXTSTEP: library and plugin
├── libathenalook/            # the look Athena: library and plugin
├── libfvwmlook/              # the look fvwm: library and plugin
├── libctwmlook/              # the look ctwm: library and plugin
├── libwindowsclassiclook/    # the look Windows Classic: library and plugin
├── libos2warplook/           # the look OS/2 Warp: library and plugin
├── libopenlooklook/          # the look OPEN LOOK: library and plugin
├── libriscoslook/            # the look RISC OS: library and plugin
├── libworkbenchlook/         # the look Workbench: library and plugin
├── libgemlook/               # the look GEM: library and plugin
├── libmetallook/             # the look Metal: library and plugin
├── libfusionlook/            # the look Fusion: library and plugin
├── libplastiklook/           # the look Plastik: library and plugin
├── libkeramiklook/           # the look Keramik: library and plugin
├── libplan9look/             # the look Plan 9: library and plugin
├── libbluecurvelook/         # the look Bluecurve: library and plugin
├── libserenityoslook/        # the look SerenityOS: library and plugin
├── libnimbuslook/            # the look Nimbus: library and plugin
├── libindustriallook/        # the look Industrial: library and plugin
├── libxfcelook/              # the look Xfce: library and plugin
├── libraleighlook/           # the look Raleigh: library and plugin
├── libqtcurvelook/           # the look QtCurve: library and plugin
├── libkde2look/              # the look KDE 2: library and plugin
├── libhumanlook/             # the look Human: library and plugin
├── libcruxlook/              # the look Crux: library and plugin
├── libkde1look/              # the look KDE 1: library and plugin
├── libmistlook/              # the look Mist: library and plugin
├── libthinicelook/           # the look ThinIce: library and plugin
├── libicewmlook/             # the look IceWM: library and plugin
├── libwindowmakerlook/       # the look Window Maker: library and plugin
├── libfluxboxlook/           # the look Fluxbox: library and plugin
├── libenlightenment16look/   # the look Enlightenment 0.16: library and plugin
├── libaftersteplook/         # the look AfterStep: library and plugin
├── libsawfishlook/           # the look Sawfish: library and plugin
├── libopenboxlook/         # the look Openbox: library and plugin
├── liboroboruslook/          # the look Oroborus: library and plugin
├── libwaimealook/            # the look Waimea: library and plugin
├── libescolook/              # the look Esco: library and plugin
├── liboceandreamlook/        # the look Ocean Dream: library and plugin
├── libaginggorillalook/      # the look AgingGorilla: library and plugin
├── libsmokeylook/            # the look Smokey: library and plugin
├── libgrandcanyonlook/       # the look Grand Canyon: library and plugin
├── libgliderlook/            # the look Glider: library and plugin
├── libsyllablelook/          # the look Syllable: library and plugin
├── libelementarylook/        # the elementary look: library and plugin
├── libyarulook/              # the Yaru look: library and plugin
└── build/                    # everything a build creates; ignored
```

## Quick start

```sh
git submodule update --init --recursive
export VCPKG_ROOT=~/vcpkg                         # vcpkg setup: see the guide of the template
cmake --workflow --preset ci                      # static, Release, -Werror, all tests
cmake --preset tidy && cmake --build --preset tidy   # clang-tidy, findings are errors
```

Every other check and preset, and how to run it locally:
[quality checks](https://dirkjink.github.io/cmake-canonical/guide/quality/#locally) of
the template. CI runs them on every pull request.

## Documentation

The workspace is set up from the template
[cmake-canonical](https://github.com/dirkjink/cmake-canonical), which states and
explains the rules; [CONVENTION.md](CONVENTION.md) leads to them.
[Dependencies](docs/dependencies.md) lists the submodules. How to contribute:
[CONTRIBUTING.md](CONTRIBUTING.md). The code uses the [MIT license](LICENSE).
Jugendstil includes [Federant](libjugendstillook/data/fonts/Federant-OFL.txt)
and [Federo](libjugendstillook/data/fonts/Federo-OFL.txt), both under the
SIL Open Font License 1.1.
The docs site, with the test evidence, the coverage report and the API
reference, is published at <https://dirkjink.github.io/NewGUI-Looks/>.
