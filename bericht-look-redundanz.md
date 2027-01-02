# Redundanter Code in den Look-Paketen

Stand: 30.12.2026, Branch `feat/syllable-look`, Commit `8969ac5`

## Ergebnis

Ja, eine zentrale Bibliothek lohnt sich. Am meisten bringt sie bei den Fuzz-Zielen und Testhilfen, nicht beim
Zeichencode.

| Bereich | Codezeilen¹ | davon redundant² | Empfehlung |
| --- | ---: | ---: | --- |
| Fuzz-Ziele | 32.376 | 30.830 (95 %) | zuerst auslagern, ohne Risiko für das Aussehen |
| Produktivcode | 125.875 | 52.964 (42 %) | teilweise auslagern, geschätzt 30 bis 40 % davon |
| Testcode | 86.322 | 16.006 (19 %) | nur die Hilfsfunktionen auslagern (rund 9.000) |

Dazu kommen rund 21.000 Zeilen CMake, die bis auf Namen fast gleich sind. Dort steht eine Zusammenlegung aber im
Konflikt mit der Vorlage cmake-canonical (Abschnitt 5).

Ich empfehle ein neues, statisch gelinktes Paket, hier `liblookcommon` genannt, und fünf Schritte, die einzeln
gemergt werden können (Abschnitt 6).

¹ Zeilen in Funktionen und Klassen, ohne Kommentare, Leerzeilen, Includes und Konstanten.
² Kopien, die über das erste Exemplar hinausgehen. Gleich heißt: derselbe Text, nachdem der Name des Looks ersetzt
wurde.

## 1. Ausgangslage

- Es gibt 62 Look-Pakete. 60 haben eine eigene `ControlLook`-Klasse, alle 62 einen eigenen `WindowDecorator`.
- Alle 60 leiten direkt von `ngui::look::ControlLook` ab und halten in `base_` den flachen Look von NewGUI, an den sie
  Beschriftungen und Abstände weiterreichen. Eine gemeinsame Zwischenschicht fehlt.
- Jedes Paket übersetzt seine Quellen zweimal: für die Bibliothek und für das Plugin.

**Vorbild im Repository:** `ctwm` und `fvwm` haben keine eigenen Steuerelemente. Sie nutzen
`athenalook::create_athena_variant()` und bringen nur Palette und Fensterrahmen mit. Das ergibt rund 1.000 statt 3.200
bis 4.700 Zeilen und zeigt, dass Abhängigkeiten zwischen Paketen samt Installation hier funktionieren.

## 2. Produktivcode

So verteilen sich die 52.964 redundanten Zeilen:

| Art | Zeilen | Eignung |
| --- | ---: | --- |
| in mindestens 10 Looks gleich, ohne Look-spezifische Abhängigkeit | 12.360 | direkt auslagerbar |
| in mindestens 10 Looks gleich, hängt aber von Konstanten oder Typen des Looks ab | 11.846 | mit Parametern oder Hooks |
| in weniger als 10 Looks gleich | 17.743 | nur in Einzelfällen, eher über Look-Familien |
| Klassendeklarationen | 11.015 | sinkt nur mit einer Basisklasse |

### 2.1 Freie Zeichen- und Geometriefunktionen

| Funktion | Looks | Varianten | Anmerkung |
| --- | ---: | ---: | --- |
| `band_of`, `inset_sides` | 60 | 1 | wörtlich gleich |
| `has_area` | 62 | 2 | die zweite Variante (ctwm, fvwm) ist gleichwertig |
| `is_on`, `shows_focus`, `text_view_height` | 59–60 | 1 | wörtlich gleich |
| `page_side` | 56 | 1 | wörtlich gleich |
| `triangle_in` | 29 | 1 | wörtlich gleich |
| `hex()` | 62 | – | in jedem Farb-Header |
| `draw_lines` | 60 | 3 | dieselbe Aufgabe, dreimal verschieden gelöst (27/26/7) |
| `draw_pattern` (Zeichenmuster) | 22 | 1 | eine weitere gleichnamige Funktion in `gem` tut etwas anderes |
| `draw_shadow` | 18 | 5 | 13 gleich, siehe 2.4 |
| `over` | 32 | 2 | zwei Rechenwege, Rundung kann abweichen |
| `scaled` | 63 Definitionen | 5 | Bezugsgröße der Schrift als Parameter |
| `draw_arrow` | 59 | 28 | **nicht** vereinheitlichen: Pfeile gehören zum Aussehen |

Auch `struct Shade` (15 Looks) und `struct Shadow` (16) sind Kandidaten.

### 2.2 Fensterrahmen

| Methode | größte gleiche Gruppe (von 62) | redundante Zeilen |
| --- | ---: | ---: |
| `has_title_bar`, `has_border` | 62 | 488 |
| `region_at` | 42 | 892 |
| `is_enabled` | 34 | 703 |
| `resize_rect` | 25 | 378 |
| `footprint` | 17 | 641 |
| `resize_areas` | 15 | 995 |

Fast alle Rahmen folgen einem von zwei Mustern: Größenänderung **außerhalb** des Fensters im Schatten (15 Looks, etwa
Breeze, Arc, Yaru) oder **auf** einem sichtbaren Rahmen. Eine Basisklasse mit Maßen als Parametern deckt beide ab.
`draw`, `draw_title` und `button_rect` bleiben im Look.

### 2.3 Steuerelemente

Diese Methoden sind in fast allen 60 Looks gleich und könnten in eine Basisklasse `ThemedControlLook`:

- `default_label_alignment`, `default_label_spacing`, `default_item_spacing`: reichen nur an `base_` weiter (60 von 60)
- `draw_scroll_bar_background` für zwei Rechtecke (60) und beide `draw_slider_triangle` (58)
- `column_title_height` (60) und `list_row_text_inset` (57), mit einem Maß als Parameter
- die vier `draw_label`: 1.964 redundante Zeilen. Der Ablauf ist gleich, verschieden ist nur `LabelStyle`; das wäre
  ein Hook.

Der Header mit der Klassendeklaration umfasst rund 300 Zeilen je Look, zusammen 18.536. Er schrumpft nur um die
Methoden, die ein Look nicht mehr selbst überschreibt. Die etwa 10.700 redundanten Zeilen dort verschwinden also
größtenteils **nicht**.

### 2.4 Kopien laufen bereits auseinander

- **`draw_shadow`:** Seit dem Mint-Look berücksichtigt die Funktion auch die Ausdehnung (`spread`) bei der Tiefe des
  Schattens. Die älteren Kopien in Adwaita und Breeze haben das nicht. Adwaita nutzt nur `spread = 0`, Breeze beim
  aktiven Fenster `spread = 1`. Nach der Rechnung sollte das kaum sichtbar sein; gerendert habe ich es nicht.
- **`is_enabled`:** 14 Looks blenden den Maximieren-Knopf bei Fenstern mit fester Größe aus, 34 nicht. Bei Waimea und
  Fluxbox ist das dokumentiert und Absicht. In einer Basisklasse muss es deshalb eine ausdrückliche Option sein.

## 3. Fuzz-Ziele

Der größte und einfachste Posten:

| Baustein | Kopien | Varianten |
| --- | ---: | ---: |
| `call_method` (311 Zeilen) | 60 | 4 |
| `FuzzInput` | 122 | 2 (je eine für Steuerelemente und Rahmen) |
| `LLVMFuzzerTestOneInput` | 122 | 4 |
| `fuzz/regression_main.cpp` (86 Zeilen) | 62 | 1 |

Die Varianten von `call_method` unterscheiden sich, soweit verglichen, in der Obergrenze für Teilstriche und in einem
abgefragten Methodennamen. Beides lässt sich parametrisieren oder zusammenführen. Im Look bleiben dann nur Look, Palette
und Grenzwert.

Der Nutzen geht über die Zeilen hinaus: Bekommt `ControlLook` eine neue Methode, muss sie heute in 60 Dateien ergänzt
werden, sonst wird sie nicht gefuzzt. Die Corpora bleiben gültig, solange die Nummern der Methoden gleich bleiben.

## 4. Testhilfen

| Hilfe | Kopien | größte gleiche Gruppe |
| --- | ---: | ---: |
| `drawn` (rendert Look oder Rahmen) | 116 | 29 (13 Varianten) |
| `is_near` | 135 | 60 |
| `OneGlyphText`, `SevenWideText` | 45 und 21 | alle gleich |
| `pixel`, `every_call`, `PrintTo` | 59–60 | alle gleich |
| `make_frame` | 62 | 28 |

Die `TEST`-Fälle selbst sollten bleiben, wo sie sind: 1.749 von 2.077 sind verschieden, sie halten die gemessenen
Werte des jeweiligen Looks fest.

## 5. Build-Dateien und Werkzeuge

- 62 `CMakeLists.txt` mit zusammen 14.652 Zeilen; 98 % der Zeilen stehen in mindestens der Hälfte der Pakete. Dazu
  `*-api-docs.cmake` (3.410), `tests/CMakeLists.txt` (2.418, alle gleich) und `*-config.cmake.in` (684).
- Technisch genügte eine Funktion wie `add_ngui_look(breeze ...)`. Sie widerspricht aber dem Ziel, dass jedes Paket
  für sich steht und der Vorlage cmake-canonical folgt. **Das gehört zuerst in der Vorlage entschieden.**
- Bei den Messwerkzeugen sind `mouse.py`, `frames.py` und `screen.py` 28 Dateien mit nur 6 verschiedenen Inhalten.
  Der Ertrag ist klein, der Aufwand auch.

## 6. Vorschlag

### Aufbau

```
liblookcommon/
  drawing      Geometrie, Linien, Muster, Schatten, Farben (hex, over, Shade)
  frame        Basisklasse für Fensterrahmen, Maße als Parameter
  controls     ThemedControlLook: Weiterreichen an base_, Hook für LabelStyle
  testing      eigenes Target: Fuzz-Treiber und Testhilfen, nie im Produkt gelinkt
```

- **Immer statisch, mit PIC und versteckten Symbolen.** So bleibt jedes Plugin eine einzelne ladbare Datei, und die
  gemeinsame Bibliothek braucht keine stabile ABI.
- **Installiert und exportiert.** Statisch gebaute Looks brauchen sie beim Linken, ihre `*-config.cmake.in` also ein
  `find_dependency`, so wie `ctwm` es für Athena macht.
- **Als internes Paket gekennzeichnet**, damit niemand außerhalb der Looks darauf aufbaut.

### Warum nicht gleich in NewGUI?

NewGUI hat mit `look/private/shared_parts.hpp` schon eine ähnliche Sammlung, sie ist aber privat. Eine öffentliche API
dort bindet beide Repositories an jede Änderung. Sinnvoll ist der umgekehrte Weg: hier erproben und Bewährtes später
übernehmen. Kandidaten sind der Fuzz-Treiber (neben `ngui/test/look_calls.hpp`) und Standardimplementierungen, etwa für
`draw_slider_triangle`.

### Schritte

| Schritt | Inhalt | Ersparnis (Codezeilen) | Risiko |
| --- | --- | ---: | --- |
| 1 | Paket anlegen, Fuzz-Treiber und `regression_main` | ca. 30.000 | gering, kein Produktivcode |
| 2 | Testhilfen | ca. 7.000–9.000 | gering |
| 3 | freie Zeichenfunktionen | ca. 7.000–9.000 | gering bis mittel, bei `over` und `draw_lines` Pixel prüfen |
| 4 | Basisklasse für Fensterrahmen | ca. 4.000–5.000 | mittel |
| 5 | `ThemedControlLook` | ca. 4.000–7.000 | mittel, viele Hooks machen sie unübersichtlich |

Die Ersparnisse der Schritte 2 bis 5 sind Schätzungen aus den Gruppen oben. Kommentare und Leerzeilen kommen hinzu.

**Absicherung:** Ab Schritt 3 vor und nach der Umstellung die Galeriebilder aller Looks erzeugen und byteweise
vergleichen. Die Tests allein reichen nicht, denn `is_near` lässt Abweichungen von 2 je Farbkanal durch. Am besten
zuerst drei verschiedene Looks umstellen, zum Beispiel Breeze, Fluxbox und Windows Classic, dann den Rest.

### Was nicht ausgelagert werden sollte

- Farben, Maße, Paletten, Pfeile, Häkchen und das Zeichnen der einzelnen Steuerelemente. Sie machen den Look aus; rund
  62.000 der 125.875 Codezeilen kommen nur in einem Look vor.
- Zufällig gleiche Methoden in wenigen Looks. Eine gemeinsame Funktion mit vielen Schaltern wäre schlechter als die
  Kopie.

### Später möglich: Look-Familien

Einige Looks sind sich so ähnlich, dass das Athena-Muster passen könnte (Anteil gemeinsamer Funktionszeilen, gemessen
am kleineren Look):

- AgingGorilla und Esco: 61 %
- Fluxbox und Openbox: 61 %
- Raleigh und ThinIce: 56 %, Mist und ThinIce: 52 %
- Oroborus, Waimea, Esco und Sawfish: 48–54 %

Das würde ich erst nach Schritt 5 neu messen, weil die Basisklassen einen Teil dieser Ähnlichkeit schon aufnehmen.

## 7. Abwägung

**Dafür:** Korrekturen wirken in allen Looks, eine neue Schnittstellenversion von NewGUI kostet weniger, und
clang-tidy prüft weniger Code. Nach dem Ninja-Protokoll entfallen auf die Fuzz-Ziele rund 15 % der summierten
Schrittzeiten im Preset `tidy` und rund 11 % in `ci`.

**Dagegen:** Die Looks sind nicht mehr unabhängig voneinander; ein Fehler in der Bibliothek trifft alle. Die Sammlung
gilt außerdem seit heute als abgeschlossen, es kommen also keine neuen Looks hinzu, bei denen sich Kopien sparen ließen.

**Fazit:** Die Schritte 1 bis 3 lohnen sich auch bei einer abgeschlossenen Sammlung. Die Schritte 4 und 5 lohnen sich
vor allem, wenn NewGUI seine Look-Schnittstelle weiter ändert oder die Looks aktiv gepflegt werden.

## 8. Methode und Grenzen

- Untersucht wurden alle versionierten `.cpp`- und `.hpp`-Dateien der 62 Pakete, ohne `tools/`. Funktionen und Klassen
  wurden an der Formatierung erkannt, von Kommentaren und Leerraum befreit und verglichen.
- Nur textgleiche Funktionen zählen. Gleichwertiger, anders geschriebener Code fehlt, die Redundanz ist insoweit eher
  unterschätzt.
- Ob eine Funktion von Look-spezifischen Konstanten oder Typen abhängt, wurde automatisch über die Namen bestimmt und
  nur in Stichproben von Hand geprüft.
- Es wurde nichts umgebaut, gebaut oder gerendert.

## 9. Zeilenanzahl nach tokei

Gemessen mit tokei 14.0.0 über alle 62 Pakete (`tokei lib*look`), auf demselben Commit. Nicht enthalten sind `docs/`,
die Dateien im Wurzelverzeichnis und `external/`.

| Bereich | Dateien | Zeilen | Code | Kommentare | Leerzeilen |
| --- | ---: | ---: | ---: | ---: | ---: |
| Produktivcode (C++) | 798 | 198.974 | 153.317 | 23.930 | 21.727 |
| Testcode (C++) | 248 | 119.080 | 96.018 | 17.582 | 5.480 |
| Fuzz-Ziele (C++) | 184 | 45.072 | 36.167 | 5.731 | 3.174 |
| Messwerkzeuge (`tools/`, alle Sprachen) | 312 | 32.159 | 26.243 | 2.519 | 3.397 |
| CMake | 186 | 20.480 | 12.845 | 5.835 | 1.800 |
| Vorlagen (`*.in`)³ | 124 | 1.986 | 1.118 | 496 | 372 |
| README (Markdown)⁴ | 62 | 693 | 0 | 507 | 186 |
| **Summe** | **1.914** | **418.444** | **325.708** | **56.600** | **36.136** |

Der Produktivcode teilt sich auf in 490 `.cpp`-Dateien mit 125.868 und 308 Header mit 27.449 Codezeilen.

**Unterschied zum Ergebnis oben:** Dort stehen für denselben Produktivcode 125.875 Codezeilen, hier 153.317. tokei
zählt auch Includes, Konstanten, `using`- und `namespace`-Zeilen, die Klonanalyse nur Funktionen und Klassen. Für
Tests (86.322 zu 96.018) und Fuzz-Ziele (32.376 zu 36.167) gilt dasselbe. Die Prozentwerte zur Redundanz beziehen sich
auf die Zählung der Klonanalyse, nicht auf tokei.

³ `version.hpp.in` und `*-config.cmake.in`; tokei führt sie wegen der Endung als „Autoconf“.
⁴ tokei zählt den Text von Markdown-Dateien als Kommentar.
