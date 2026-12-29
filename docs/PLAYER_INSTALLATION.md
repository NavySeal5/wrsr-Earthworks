# Earthworks Planning

Terrain planning and scheduled earthworks for **Workers & Resources: Soviet Republic**.

Original developer: NavySeal. Original Workshop item: [Earthworks (3839682596)](https://steamcommunity.com/sharedfiles/filedetails/?id=3839682596).

Target version: `0.16.118-r8-5b-launcher-fallback` | Game: `1.2.0.9` (Windows x64, DirectX 11.1) | TesmioLoader: `0.4.6`, API 4.

[Deutsch](#deutsch) | [English](#english) | [Русский](#русский)

## Deutsch

### Was bietet Earthworks?

Plane Erdarbeiten in benannten Projekten mit mehreren Planungsflächen. Lege Umrisse, Sollhöhen, Maße, Neigungen und Böschungen fest, begutachte die geplanten Geländeänderungen und lasse geeignete Maschinen die Erdarbeiten ausführen. Die Planung und die tatsächliche Geländebearbeitung sind getrennt: Erst das Starten einer Planungsfläche setzt die Erdarbeiten in Gang.

### Installation und Aktualisierung

TesmioLoader lädt Earthworks und Vanilla UI Extender direkt aus dem Steam Workshop. Steam installiert und aktualisiert beide Plugins automatisch. Du musst weder ein Installationsprogramm für die Plugins ausführen noch DLLs kopieren.

1. Beende das Spiel und den Launcher. Richte [TesmioLoader 0.4.6](https://steamcommunity.com/sharedfiles/filedetails/?id=3773169177) einmalig nach der Anleitung auf der Workshop-Seite ein, falls nötig.
2. Abonniere [Earthworks](https://steamcommunity.com/sharedfiles/filedetails/?id=3839682596) und [Vanilla UI Extender](https://steamcommunity.com/sharedfiles/filedetails/?id=3865934143). Beide sind erforderlich. Warte, bis Steam beide Downloads abgeschlossen hat.
3. Aktiviere beide Plugins in TesmioLoader. Starte das Spiel über den Launcher und öffne **Geländewerkzeuge**.

**Wechsel von einer manuellen Installation.** Lokale DLLs haben Vorrang. Beende das Spiel und den Launcher. Verschiebe vorhandene lokale Kopien von `EarthworksPlanning.dll` und `VanillaUIExtender.dll` aus `tesmioloader\plugins`. Lass die Workshop-Ordner unverändert. Prüfe nach dem Neustart die Pfade in `tesmioloader\tesmioloader.log`.

**Deinstallation.** Beende das Spiel. Deaktiviere Earthworks in TesmioLoader und beende das Earthworks-Abonnement im Steam Workshop. Behalte Vanilla UI Extender, wenn andere Mods das Plugin benötigen. Lade keine Republik, der benötigte Gebäude fehlen.

RML ist eine Alternative, die für diese Spielversion noch nicht im Spiel geprüft wurde. Verwende pro Spielsitzung nur einen Loader für Earthworks.

### Geländewerkzeuge und Sprache

Der Bagger öffnet die Projekte. Das grüne Plus öffnet den Editor für das gewählte Projekt oder setzt den Entwurf fort. Ohne Projekt öffnet sich die Projektauswahl. Die blauen Zeichnungen öffnen die Vorlagenbibliothek. Editor und Bibliothek bleiben offen, wenn du das Projektfenster schließt.

Mit Vanilla UI Extender ab Version 1.26 zeigt ein grüner Punkt ein geöffnetes Fenster an. Ein weiterer Klick schließt das Fenster oder stellt es wieder her, wenn es minimiert ist. Beim Wiederherstellen eines pausierten Entwurfs bleibt das Zeichnen angehalten. Mit dem grünen Plus kannst du einen Entwurf schließen und später fortsetzen. Das **X** im Editor verwirft den Entwurf.

**Übergangsregelung.** Earthworks benötigt jetzt Vanilla UI Extender. Fehlt das Plugin, ist es deaktiviert oder zu alt, erscheint beim Spielstart einmal ein Hinweis im Hauptmenü. Schließe ihn mit **OK**, **X** oder **Esc**. Die Unterstützung ohne das Plugin ist vorübergehend. Fehlt eine der drei Schaltflächen, öffne die Projekte über die separate Earthworks-Schaltfläche oder **Strg+Komma**.

Wähle im Einstellungsmenü Deutsch, English oder Русский. Bei der ersten Verwendung ist Englisch voreingestellt. Die Mod-Sprache wird gespeichert und lässt sich unabhängig von der Spielsprache ändern. Die Gebäudenamen richten sich dagegen nach der Spielsprache (DE/EN/RU, sonst englischer Rückfalltext). Bereits vergebene Projekt-, Flächen- und Vorlagennamen werden nicht umbenannt.

### Erste Erdarbeiten

1. Erstelle ein Projekt im Hauptfenster. Baue einen Earthworks-Betriebshof im Depot-Baumenü und weise ihn dem Projekt zu.
2. Parke geeignete Bulldozer oder Bagger dort. Andere Fahrzeuge liefern keine Earthworks-Leistung. Ein Betriebshof gehört höchstens einem Projekt; mehrere Betriebshöfe können gemeinsam ein Projekt versorgen.
3. Erstelle eine neue Planungsfläche. Wähle freies Zeichnen, Quadrat oder Rechteck vor dem ersten Punkt. Optional kannst du neue Punkte am Raster ausrichten. Freie Polygone haben 3 bis 32 Punkte mit mindestens 5 m Punktabstand. Quadrate und Rechtecke legst du über zwei gegenüberliegende Ecken fest.
4. Wähle Planungspunkte und bearbeite ihre Sollhöhen. Shift-Klick ermöglicht Mehrfachauswahl. "Höhe übernehmen" misst nach einem Geländeklick dieselbe Höhe für alle ausgewählten Punkte. Plus/Minus verändert Höhen um 1 m, mit Ctrl um 10 m; mit Shift gelten die Plus/Minus-Änderungen für alle Punkte.
5. Prüfe Rastervorschau, Abtrag und Aufschüttung. Speichere die Planungsfläche. Erst "Starten" lässt die Maschinen arbeiten. Du kannst Erdarbeiten pausieren, fortsetzen und überprüfen sowie die Reihenfolge der Planungsflächen ändern.

| Betriebshof | Stellplätze | Fahrzeugstationen |
| --- | ---: | ---: |
| Earthworks-Betriebshof (Klein) | 4 | 1 |
| Earthworks-Betriebshof (Mittel) | 8 | 1 |
| Earthworks-Betriebshof (Groß) | 20 | 2 |

Die erste geeignete gestartete Planungsfläche eines Projekts nutzt die gemeinsame Maschinenleistung; pausierte oder zu überprüfende Flächen werden übersprungen. Der Maschineninspektor hilft bei der Kontrolle geeigneter Fahrzeuge. Betriebshofzuweisungen lassen sich aufheben; die Liste kann aktualisiert und auf alle Betriebshöfe erweitert werden. Planungsflächen können umbenannt, ein- und ausgeblendet oder gelöscht werden. Das Löschen eines Plans setzt das Gelände nicht zurück. Die ursprüngliche Standardleistung beträgt bei 1x Arbeitsgeschwindigkeit 250 m³ je Spieltag pro angezeigtem Speed/Level-Punkt eines geeigneten Fahrzeugs. Die einstellbare Arbeitsgeschwindigkeit und optionale entfernungsabhängige Leistung beeinflussen Kapazität und Schätzungen. Letztere ist standardmäßig aus und kein maximaler Betriebsradius. Arbeiter sind nicht erforderlich. Projekte, Flächen, Zuweisungen und Fortschritt werden passend zum Spielstand gespeichert; Vorlagen sind davon getrennt.

### Alle Planungswerkzeuge auf einen Blick

| Werkzeug | Funktion |
| --- | --- |
| Flächenplanung | Umriss und Sollhöhen bearbeiten, Punkte hinzufügen/entfernen, Mehrfachauswahl, Höhe messen, Vorschau, Abtrag und Aufschüttung. |
| Steigungsanzeige | Neigung zum nächsten Punkt gleichzeitig in Grad und Prozent; Höhenunterschied und horizontaler Abstand. Die Richtung bestimmt das Vorzeichen. |
| Rückgängig / Wiederherstellen | Bis zu 32 Planungsschritte pro Sitzung; eine übernommene Änderung oder abgeschlossene Geste zählt als ein Schritt. Eine neue Änderung nach Rückgängig verwirft den Wiederherstellungsverlauf. Bereits ausgeführte Erdarbeiten werden nicht rückgängig gemacht. |
| Maßeditor | Länge P1-P2, Breite P2-P3 und absolute Ausrichtung einer vollständigen rechteckigen Fläche mit fester Ecke einstellen. Nur drehen: gültige Polygone um Mittelpunkt oder Ecke relativ drehen. Sollhöhen bleiben erhalten; Neigungen können sich bei Größenänderungen ändern. Ausrichtung: +X = 0°, +Z = 90°. |
| Neigungseditor: Punktneigung | Ausgangs- und Zielpunkt wählen, Neigung in Prozent oder Grad eingeben. Ausgangshöhe bleibt fest, Zielhöhe wird berechnet. |
| Neigungseditor: Flächeneditor | Anker und Richtung festlegen; Längs- und Querneigung unabhängig in Prozent oder Grad einstellen. Ebene oder geneigte Kronenflächen, Dämme, Rampen und Einschnitte planen. Individuelle Böschungsneigungen je Außenkante: positive Werte für Abtrag/Aufschüttung, 0 für ursprünglichen Übergang. Abtrag und Aufschüttung sind auch entlang derselben Kante möglich. Schematische Vorschau der virtuellen Ebene. |
| Geländeprofil-Editor | Tatsächliches Gelände und geplantes Profil im Längsschnitt, Querschnitt oder freien Schnitt A/B vergleichen. Schnittposition verschiebt nur den Schnitt. Geländemessung bei Bedarf, Ist/Soll, Abtrag/Aufschüttung, Messwerte und visuelle Skalierung. Profilpunkte A/B ziehen (Shift gemeinsam) oder einzelne Planungspunkte bearbeiten. Braun = Ist, Blau = Soll, Grün = unverblendete Steuerlinie; Grün/Rot markieren Aufschüttung/Abtrag. Außerhalb der Fläche nur Ist. Vorschau übernehmen oder verwerfen. |
| Duplizieren | Gespeicherte Planungsflächen direkt im aktuellen Projekt auf der Karte platzieren, ohne eine Vorlage zu speichern. Unabhängige Kopien einer Planungsfläche oder eines ganzen Projekts mit neuen IDs; relative Lage der Flächen bleibt erhalten. Arbeitsfortschritt, Maschinen und Betriebshofzuweisungen werden nicht kopiert. |
| Vorlagenbibliothek | Flächen oder Projekte als benannte Vorlagen mit Beschreibung speichern; filtern, suchen, Vorschau, umbenennen, duplizieren, löschen, importieren, exportieren, aktualisieren und Ordner öffnen. Vorlagen als `.ewblueprint`-Dateien (UTF-8 JSON v1) zwischen Karten, Spielständen oder Spielern austauschen. |
| Platzierung | "Direkt auf der Karte platzieren" oder im Bereich "Präzise Platzierung" X/Z, Richtung und Höhenbezug wählen und mit "Platzierung bestätigen" abschließen. Relative Höhen sind bei der Auswahl einer Vorlage voreingestellt. Absolute Höhen erhalten die gespeicherten Sollhöhen. Relative Höhen nutzen einen gemeinsamen P1-Höhenbezug und erhalten die Höhenunterschiede aller Punkte und Flächen. Platzieren startet keine Erdarbeiten. |
| Einstellungen | Persistente Sprache, Fensterposition/-größe, Layout zurücksetzen, hoher Kontrast/Winterraster, Arbeitsgeschwindigkeit, optionale Entfernungsleistung und Schwellenwerte. Info-Symbole erläutern die zugehörigen Funktionen. Diagnose ist standardmäßig ausgeschaltet. |

Die Flächenplanung startet mit 500 UI-Pixeln Breite und lässt sich auf 420 UI-Pixel verkleinern, sofern der Bildschirm dies zulässt. Vorlagenaktionen und die ausklappbare Vorschau befinden sich direkt unter der Vorlagenliste.

Weitere Kartensteuerung: Shift+Ziehen innerhalb einer vollständigen bearbeitbaren Fläche verschiebt sie; Strg+Mausrad dreht sie pro Mausradschritt um 5° um den gewählten Drehpunkt. Während der Kartenplatzierung dreht dieselbe Steuerung Flächen- und Projektvorlagen sowie direkte Flächenkopien um ihren gemeinsamen Bezugspunkt. Nach oben scrollen erhöht den Drehwinkel, nach unten verringert ihn. Ohne Strg zoomt das Mausrad. Alt bleibt der Spielkamera vorbehalten. Die numerische Drehwinkeleingabe bleibt verfügbar. Die ursprünglichen Neigungsgrenzen sind wählbar: Keine (kein durch diese Einstellung gesetztes Limit), Straßen (16 %), Basisspiel (75,36 % bzw. 37°). Die ursprünglichen Planungs- und Überlappungsregeln bleiben wirksam.

Minus und Plus in den Zahlenfeldern: Punkt-, Längs- und Querneigung ändern sich um 0,1 Prozentpunkte oder 0,1 Grad. Individuelle Böschungsneigungen ändern sich um 1 Prozentpunkt oder 0,1 Grad. Länge und Breite ändern sich um 1 m; Ausrichtung und Drehwinkel im Maßeditor sowie der numerische Drehwinkel in der Vorlagenbibliothek um 1 Grad. Genaue Werte können weiterhin direkt eingegeben werden. Änderungen im Neigungs- und Maßeditor werden wie bisher erst mit der jeweiligen Übernehmen-Schaltfläche in die Planung übernommen.

Bei der Kartenplatzierung einer Vorlage oder einer direkt duplizierten Planungsfläche werden die geöffneten Earthworks-Fenster vorübergehend auf ihre Titelleisten verkleinert. Ein Kartenklick oder Escape beendet das Werkzeug und stellt die vorherige Ansicht wieder her. Bereits manuell minimierte Fenster bleiben minimiert. Nach einem Wechsel der Planungsfläche gelten die normalen Regeln für die zugehörigen Editoren. Das Einstellungsfenster hat eine Mindestgröße von 440 × 300 UI-Pixeln (soweit der Bildschirm dies zulässt), einen Größenanfasser unten links und eine scrollbare Inhaltsfläche. Position und Größe werden gespeichert; der Layout-Reset stellt die Standardwerte wieder her.

### Kurze Einstellbeispiele

- **3 % Steigung:** Bei 100 m horizontalem Abstand und Ausgangshöhe 20 m ergibt +3 % eine Zielhöhe von 23 m (ca. +1,718°). Umgekehrte Richtung dreht das Vorzeichen.
- **Straßendamm:** Rechteck 200 × 30 m, Anker auf 30 m, Richtung entlang der 200-m-Kante, Längsneigung +3 %, Querneigung 0 %. Das andere Ende liegt auf 36 m; quer bleibt die Krone waagerecht. L=0 und T=0 ergeben eine horizontal geplante Ebene. Individuelle Böschungen beanspruchen Platz innerhalb der Fläche; die tatsächliche Kronenbreite hängt vom Gelände ab.
- **Vorlage auf höherem Gelände:** Alte Bezugshöhe 30 m, alter Boden am Bezugspunkt 27 m. Neuer Boden 45 m ergibt bei relativer Platzierung eine Bezugshöhe von 48 m. Alle anderen Höhen behalten ihren Abstand zur Bezugshöhe.

### Persönliche Vorlagen und Sicherung

Öffne nach dem Update einmal die Vorlagenbibliothek. Sie übernimmt bei Bedarf alte Vorlagen aus den bekannten bisherigen Plugin-Speicherorten nach `%LOCALAPPDATA%\EarthworksPlanning\Blueprints` (`Sites` und `Projects`). Die Originale bleiben erhalten. Identische gleichnamige Dateien werden übersprungen, abweichende gleichnamige Dateien erhalten eine freie Nummer. Die leere Verzeichnismarkierung `.migration-v1-complete` kennzeichnet die abgeschlossene Übernahme. Entferne sie nicht im normalen Betrieb. "Vorlagenordner öffnen" öffnet den aktuellen Speicherort; "Bibliothek aktualisieren" liest extern hinzugefügte Dateien ein. Es gibt keine automatische Cloud-Sicherung. Sichere `Blueprints`, `%LOCALAPPDATA%\EarthworksPlanning\settings.ini` und deine Spielstände separat.

### Bekannte Einschränkungen und Hilfe

- Erdarbeiten verbrauchen kein Geld, keinen Kraftstoff und keinen abgebauten Schotter. Kraftstofflagerung und Betankung sind nicht vorgesehen; der Tank ist dekorativ.
- Natürliche Raster- und Rundungseffekte sind möglich. Eine geplante Neigung garantiert nicht die Baubarkeit von Straßen oder Gleisen. Es gibt keine automatische Optimierung der Kronenbreite. Der Geländeprofil-Editor ist freiwillig; eine Vermessung ist für normale Arbeiten nicht erforderlich.
- Bei der Gebäudeinitialisierung können drei Meldungen `Failed to open ..._native_en.txt\building.ini` erscheinen. Die deutschen Gebäudenamen waren mit den Sprachregistrierungen im Spiel vorhanden. In den beobachteten Sitzungen wurde keine funktionale Beeinträchtigung festgestellt; die genaue interne Parserursache ist nicht geklärt. Die Registrierungen bleiben erhalten, die Meldungen werden nicht unterdrückt. Native englische/russische Clienttests wurden nicht durchgeführt.
- Bei echten Lade-, Hook-, Speicher- oder Geländefehlern prüfe das Spiel- und Loader-Protokoll. Native Hooks prüfen ihre Zielsignatur; ein fehlgeschlagener Hook bleibt deaktiviert. Melde Mod-Version, Spielversion, Loader-Version und konkrete Schritte zur Reproduktion. Sichere vor Untersuchungen deinen Spielstand.

## English

### What Earthworks does

Plan terrain work in named Projects with multiple Sites. Set outlines, target heights, dimensions, grades and side slopes, preview the planned terrain, and assign eligible machines to carry out the work. Editing and placing plans never starts earthworks automatically; start the Site separately when it is ready.

### Installation and updates

TesmioLoader loads Earthworks and Vanilla UI Extender directly from Steam Workshop. Steam installs and updates both plugins automatically. You do not need to run a plugin installer or copy DLLs.

1. Close the game and the launcher. If needed, set up [TesmioLoader 0.4.6](https://steamcommunity.com/sharedfiles/filedetails/?id=3773169177) once as shown on its Workshop page.
2. Subscribe to [Earthworks](https://steamcommunity.com/sharedfiles/filedetails/?id=3839682596) and [Vanilla UI Extender](https://steamcommunity.com/sharedfiles/filedetails/?id=3865934143). Both are required. Wait for Steam to finish both downloads.
3. Enable both plugins in TesmioLoader. Start the game from the launcher and open **Terrain tools**.

**Switching from a manual installation.** Local DLLs take priority. Close the game and the launcher. Move any local copies of `EarthworksPlanning.dll` and `VanillaUIExtender.dll` out of `tesmioloader\plugins`. Leave the Workshop folders intact. After you restart, check the paths in `tesmioloader\tesmioloader.log`.

**Removal.** Close the game. Disable Earthworks in TesmioLoader and unsubscribe from Earthworks in Steam Workshop. Keep Vanilla UI Extender if other mods need it. Do not load a republic if required buildings are missing.

RML is an alternative loader. Its operation with this game version is unconfirmed. Use only one loader for Earthworks in each session.

### Terrain tools and language

The excavator opens **Projects**. The green plus opens **New Site** for the selected Project or continues a draft. If no Project is selected, select or create one in **Projects**, then click the plus again. The blue drawings open the **Blueprint Library**. You can close **Projects** and continue to use the editor and library.

With Vanilla UI Extender 1.26 or later, a green light shows that a window is open. Click its button again to close it. If the window is minimized, the light stays on and a click restores it. A paused draft stays paused when you restore it. Use the plus to hide an open draft and to open it again. The editor **X** discards the draft. Save or discard your draft before you place a Blueprint.

**Temporary backward compatibility.** Earthworks now requires Vanilla UI Extender. If the plugin is missing, disabled or too old, a notice appears once at the main menu. Select **OK** or **X**, or press **Escape**. Support without the extender is temporary. If a menu button is missing, open Projects with the separate Earthworks button or **Ctrl+comma**.

Select Deutsch, English or Русский in Settings. The mod language persists independently of the game language. Native building names follow the game client language (EN/DE/RU, English fallback otherwise). Existing Project, Site and template names are not translated.

### Your first Site

1. Create a Project. Build an Earthworks Facility from the Depots category and assign it to the Project. Park eligible bulldozers or excavators there. Each facility belongs to at most one Project; multiple facilities can serve one Project.
2. Choose New Site and select Free draw, Square or Rectangle before placing the first point. Optional grid snapping applies to new points. A free polygon has 3 to 32 points with at least 5 m between points. Draw a square or rectangle using opposite corners.
3. Select points (Shift-click for multiple points) and enter target heights. Sample selected measures a terrain height after you click the map and assigns it to all selected points. Plus/minus changes height by 1 m, Ctrl by 10 m; Shift with plus/minus applies to all points.
4. Review the wireframe and cut/fill estimates, then Save Site. Start the Site separately. Pause, resume, review or reorder the work as needed.

| Facility | Parking positions | Vehicle stations |
| --- | ---: | ---: |
| Earthworks Facility (Small) | 4 | 1 |
| Earthworks Facility (Medium) | 8 | 1 |
| Earthworks Facility (Large) | 20 | 2 |

The first eligible started Site in a Project uses the pooled capacity of its assigned facilities; paused Sites and Sites requiring review are skipped. The machine inspector shows eligible vehicles. Facility assignments can be removed, and the facility list can be refreshed or expanded to show all facilities. Sites can be renamed, shown, hidden or deleted; deleting a plan does not restore the terrain. At 1x work speed the original base rate is 250 m³ per in-game day for each displayed Speed/Level point of an eligible vehicle. Site speed and optional distance-based contribution affect capacity and estimates. Distance contribution defaults to off and is not a maximum operating radius. Workers are not required. Projects, Sites, assignments and progress are stored with the corresponding save; the template library is separate.

### Planning tools and features

| Tool | Purpose |
| --- | --- |
| Site Editor | Edit outlines and heights, add/remove points, select multiple points, sample height, preview and estimate cut/fill. |
| Edge slopes | Show signed slope to the next point in both degrees and percent, with elevation difference and horizontal distance. |
| Undo / Redo | Up to 32 planning steps per session. Each applied edit or completed gesture counts as one step. New edits after Undo discard Redo history. Does not reverse terrain already moved by machines. |
| Dimensions Editor | Set exact length P1-P2, width P2-P3 and absolute heading of a complete rectangular Site using a fixed corner. Rotate only turns valid polygons by a relative angle about the centre or a corner. Heights stay unchanged; resizing can change slopes. Heading: +X = 0°, +Z = 90°. |
| Slope Editor: Point Slope Editor | Choose From and To points and enter a signed slope in percent or degrees. The From height stays fixed; the To height is calculated. |
| Slope Editor: Grading Editor | Select an anchor and direction, set independent longitudinal and transverse slopes in percent or degrees. Plan platforms, embankments, sloped connections and cuttings. Set individual side slopes per edge (positive for cut or fill; zero retains the original transition). Cut and fill may occur along the same edge. The diagram shows a virtual plane, not a measured terrain section. |
| Terrain Cross Section Editor | Inspect existing and planned terrain along longitudinal, transverse or freely selected A/B sections. Move the section without changing heights. Survey on demand; inspect cut/fill, hover values and visual scale. Drag Profile Points A/B (Shift together), or edit an individual planning point; apply changes or discard the preview. Brown = existing terrain, blue = target, green = unblended control line; green/red areas indicate fill/cut. Outside the Site, only existing terrain is shown. |
| Duplicate | Place a saved Site copy directly in its current Project without saving a template. Create independent copies of Sites or Projects, with new IDs and preserved relative positions. Work progress, machines and facility assignments are not copied. |
| Blueprint Library | Save named Site/Project templates with descriptions; filter, search, preview, rename, duplicate, delete, import, export, refresh and open the folder. Share `.ewblueprint` files (UTF-8 JSON v1) between maps, saves or players. |
| Placement | Use "Place directly on map", or choose X/Z coordinates, heading and height reference under "Precise placement" and click "Confirm placement". Relative heights are the default when selecting a template. Absolute heights retain saved elevations; relative heights use one common P1 reference and retain height differences across all points and Sites. No earthworks start on placement. |
| Settings | Persistent language and window positions/sizes, reset layout, high contrast/winter grid, Site speed, optional distance contribution and thresholds. Information icons explain tools. Diagnostics default to off. |

English is the default interface language on first use. The Site Editor starts at 500 UI pixels wide and can be resized to 420 UI pixels when the screen allows it. Template actions sit below the list; the expandable preview is directly below them.

Shift-drag inside a complete editable Site moves its footprint; Ctrl+mouse wheel rotates it by 5° per detent around the selected pivot. During map placement, the same shortcut rotates a Site or Project template or direct Site copy around its shared reference point. Scroll up to increase the angle, down to decrease it. The ordinary wheel zooms; Alt remains available to the game camera. Numeric rotation remains available. Existing slope limits are selectable: None (no limit imposed by that setting), Roads (16%), Vanilla (75.36%, or 37°). Original planning and overlap rules still apply.

Minus and plus in numeric fields change point, longitudinal and transverse slopes by 0.1 percentage points or 0.1 degrees. Individual side slopes change by 1 percentage point or 0.1 degrees. Length and width change by 1 m; orientation and rotation angles in the Dimensions Editor and the numeric template rotation angle change by 1 degree. You can still enter exact values directly. Slope and dimension edits update the plan only with the existing Apply buttons.

During map placement of a template or a direct Site copy, open Earthworks windows temporarily collapse to their title bars. A successful map click or Escape ends the tool and restores the previous view. Windows that were manually minimized stay minimized. When the selected Site changes, the usual rules for its editors apply. Settings has a minimum size of 440 × 300 UI pixels when the screen allows it, a bottom-left resize grip and scrollable contents. Its position and size are saved; Reset UI layout restores defaults.

### Quick examples

- **3% slope:** With a 100 m horizontal run and a starting height of 20 m, +3% gives a target height of 23 m (about +1.718°). Reversing the direction reverses the sign.
- **Road embankment:** Use a 200 × 30 m rectangle, anchor height 30 m, direction along the 200 m edge, longitudinal slope +3%, transverse slope 0%. The far end is 36 m high and the crown is level across its width. L=0 and T=0 create a horizontal planned plane. Individual side slopes occupy space within the Site; actual crown width depends on the terrain.
- **Relative template placement:** Original reference elevation 30 m, original ground 27 m, new ground 45 m. The new reference elevation is 48 m; all other heights retain their offsets from the reference.

### Personal templates and backups

Open the Blueprint Library once after updating. Legacy templates from known plugin locations are copied when needed to `%LOCALAPPDATA%\EarthworksPlanning\Blueprints` (`Sites` and `Projects`). Originals remain intact. Identical files with the same name are skipped; conflicting files with different contents receive a free numbered name. The empty `.migration-v1-complete` directory marks completed migration. Do not remove it during ordinary use. Open blueprint folder opens the current location; Refresh library reads files added externally. There is no automatic cloud backup. Back up `Blueprints`, `%LOCALAPPDATA%\EarthworksPlanning\settings.ini` and game saves separately.

### Known issues, limits and help

- Terrain work consumes no money, fuel or quarried stone. Facility fuel storage and refuelling are not implemented; the visible tank is decorative.
- Natural grid and rounding effects can occur. A planned slope does not guarantee road or track construction. No automatic crown-width optimisation is provided. Terrain sections are optional; surveying is not required for normal work.
- The game log can report three `Failed to open ..._native_en.txt\building.ini` lookups during building initialization. Native German names were confirmed with the registrations intact. No functional impairment was observed in those sessions; the exact internal parser cause remains unverified. Registrations are retained and messages are not suppressed. Native English/Russian client playtests were not performed.
- For actual loading, hook, save or terrain errors, check the game and loader logs. Native hooks check their target signatures; a failed hook remains disabled. Report the mod, game and loader versions and reproduction steps. Back up your save before investigating.

## Русский

### Возможности Earthworks

Планируйте земляные работы в именованных проектах с несколькими участками. Задавайте контуры, проектные отметки, размеры, уклоны и откосы, просматривайте план и назначайте подходящие машины для выполнения работ. Редактирование и размещение плана не запускают земляные работы: готовый участок нужно запустить отдельно.

### Установка и обновление

TesmioLoader загружает Earthworks и Vanilla UI Extender прямо из Мастерской Steam. Steam автоматически устанавливает и обновляет оба плагина. Запускать установщик плагинов или копировать файлы DLL не нужно.

1. Закройте игру и программу запуска. Если [TesmioLoader 0.4.6](https://steamcommunity.com/sharedfiles/filedetails/?id=3773169177) ещё не установлен, следуйте инструкции на его странице в Мастерской.
2. Подпишитесь на [Earthworks](https://steamcommunity.com/sharedfiles/filedetails/?id=3839682596) и [Vanilla UI Extender](https://steamcommunity.com/sharedfiles/filedetails/?id=3865934143). Оба мода обязательны. Дождитесь окончания загрузки обоих модов.
3. Включите оба плагина в TesmioLoader. Запустите игру через TesmioLoader и откройте меню **Инструменты ландшафта**.

**Переход с ручной установки.** Локальные копии DLL имеют приоритет. Закройте игру и программу запуска. Если в папке `tesmioloader\plugins` есть локальные копии `EarthworksPlanning.dll` или `VanillaUIExtender.dll`, переместите их из этой папки. Оставьте папки Мастерской без изменений. После перезапуска проверьте пути в журнале `tesmioloader\tesmioloader.log`.

**Удаление.** Закройте игру. Отключите Earthworks в TesmioLoader и отмените подписку на Earthworks в Мастерской Steam. Оставьте Vanilla UI Extender, если он нужен другим модам. Не загружайте республику, если отсутствуют необходимые здания.

RML — альтернативный загрузчик. Его работа с этой версией игры ещё не проверена. Используйте только один загрузчик для Earthworks в каждом сеансе игры.

### Инструменты ландшафта и язык

Экскаватор открывает окно проектов. Зелёный плюс открывает редактор нового участка в выбранном проекте или продолжает черновик. Если проект не выбран, откроется окно проектов. Синие чертежи открывают библиотеку шаблонов. Редактор и библиотека остаются открытыми после закрытия окна проектов.

В Vanilla UI Extender версии 1.26 или новее зелёная точка показывает, что окно открыто. Нажмите кнопку ещё раз, чтобы закрыть окно. Если окно свёрнуто, точка остаётся видимой, а нажатие восстанавливает окно. При восстановлении окна приостановленное рисование не возобновляется. Зелёный плюс позволяет закрыть черновик и продолжить его позже. Кнопка **X** в редакторе удаляет черновик.

**Временная обратная совместимость.** Теперь для Earthworks нужен Vanilla UI Extender. Если плагин отсутствует, отключён или устарел, при первом открытии главного меню появится уведомление. Нажмите **ОК**, **X** или **Esc**. Работа без плагина поддерживается временно. Если в меню нет хотя бы одной кнопки, откройте проекты отдельной кнопкой Earthworks или сочетанием **Ctrl+запятая**.

В настройках выберите Deutsch, English или Русский. Язык интерфейса сохраняется независимо от языка игры. Названия зданий зависят от языка игры (EN/DE/RU, для остальных языков используется английский текст). Уже заданные названия проектов, участков и шаблонов не переводятся.

### Первые земляные работы

1. Создайте проект. Постройте базу Earthworks в категории депо и назначьте её проекту. Разместите на базе подходящие бульдозеры или экскаваторы. Каждая база может быть назначена только одному проекту; один проект может использовать несколько баз.
2. Создайте новый участок. До первой точки выберите свободное рисование, квадрат или прямоугольник. Для новых точек можно включить привязку к сетке. Свободный многоугольник содержит от 3 до 32 точек с расстоянием не менее 5 м между ними. Квадрат и прямоугольник задаются двумя противоположными углами.
3. Выберите точки (Shift+щелчок для нескольких точек) и задайте проектные отметки. Команда "Взять высоту рельефа" после щелчка по местности присваивает всем выбранным точкам одну измеренную высоту. Плюс и минус изменяют отметки на 1 м, с Ctrl на 10 м, с Shift применяются ко всем точкам.
4. Проверьте сетку предпросмотра, объёмы выемки и насыпи, затем сохраните участок. Запустите работы отдельно. Работы можно приостанавливать, продолжать, проверять и менять их очерёдность.

| База | Стояночные места | Транспортные станции |
| --- | ---: | ---: |
| База Earthworks (малая) | 4 | 1 |
| База Earthworks (средняя) | 8 | 1 |
| База Earthworks (большая) | 20 | 2 |

Первый подходящий запущенный участок проекта использует суммарную производительность назначенных баз; приостановленные участки и участки, требующие проверки, пропускаются. Инспектор машин показывает подходящую технику. Назначение базы можно снять, список баз обновить или показать все базы. Участки можно переименовывать, показывать, скрывать и удалять; удаление плана не восстанавливает рельеф. При скорости работ 1x исходная базовая производительность составляет 250 м³ за игровой день на каждый отображаемый пункт скорости/уровня подходящей машины. Скорость работ и необязательная зависимость производительности от расстояния влияют на расчёты. Учёт расстояния по умолчанию выключен и не задаёт максимальный радиус работы. Рабочие не требуются. Проекты, участки, назначения и ход работ сохраняются вместе с соответствующим сохранением игры; библиотека шаблонов хранится отдельно.

### Инструменты планирования

| Инструмент | Назначение |
| --- | --- |
| Редактор участка | Контуры и проектные отметки, добавление и удаление точек, множественный выбор, измерение высоты, предпросмотр, расчёт выемки и насыпи. |
| Уклоны сторон | Уклон к следующей точке одновременно в градусах и процентах, с перепадом высоты и горизонтальным расстоянием. Знак зависит от направления. |
| Отменить / Повторить | До 32 действий планирования за сеанс. Применённое изменение или завершённое перетаскивание считается одним действием. Новое изменение после отмены сбрасывает возможность повторения. Уже выполненные земляные работы не отменяются. |
| Редактор размеров | Точные длина P1-P2, ширина P2-P3 и абсолютное направление полного прямоугольного участка с фиксированным углом. "Только поворот" поворачивает допустимые многоугольники на относительный угол вокруг центра или угла. Отметки сохраняются; изменение размеров может изменить уклоны. Направление: +X = 0°, +Z = 90°. |
| Редактор уклонов: уклон между точками | Выберите исходную и конечную точки и задайте уклон со знаком в процентах или градусах. Исходная отметка сохраняется, конечная вычисляется. |
| Редактор уклонов: Редактор планировки участка | Опорная точка и направление, независимые продольный и поперечный уклоны в процентах или градусах. Планирование площадок, насыпей, съездов и выемок. Индивидуальные уклоны откосов для каждой стороны: положительные значения для выемки и насыпи, 0 сохраняет исходный переход. Выемка и насыпь возможны и вдоль одной стороны. Схема показывает условную плоскость, а не измеренный профиль. |
| Редактор профиля рельефа | Сравнивайте существующий и проектный рельеф в продольном, поперечном или свободном сечении A/B. Перемещайте сечение без изменения отметок. Измеряйте рельеф по запросу, просматривайте выемку и насыпь, числовые значения и масштаб. Перетаскивайте точки профиля A/B (Shift вместе) или редактируйте отдельную точку участка. Применяйте изменения или отменяйте предпросмотр. Коричневый цвет: существующий рельеф, синий: проектный, зелёный: управляющая линия без перехода; зелёные/красные области показывают насыпь/выемку. Вне участка показан только существующий рельеф. |
| Дублирование | Размещайте копию сохранённого участка прямо в текущем проекте без сохранения шаблона. Независимые копии участков и проектов с новыми идентификаторами и сохранением взаимного расположения. Ход работ, машины и назначенные базы не копируются. |
| Библиотека шаблонов | Сохранение участков и проектов с именем и описанием, фильтрация, поиск, предпросмотр, переименование, дублирование, удаление, импорт, экспорт, обновление и открытие папки. Файлы `.ewblueprint` (UTF-8 JSON v1) можно использовать на разных картах и в разных сохранениях или передавать другим игрокам. |
| Размещение | Используйте "Разместить прямо на карте" или задайте координаты X/Z, направление и опорную высоту в разделе "Точное размещение", затем нажмите "Подтвердить размещение". При выборе шаблона по умолчанию используются относительные отметки. Абсолютные отметки сохраняются; относительные используют общую точку P1, сохраняя перепады высот всех точек и участков. Размещение не запускает работы. |
| Настройки | Сохранение языка, положения и размеров окон, сброс расположения окон, высокий контраст/зимняя сетка, скорость работ, необязательный учёт расстояния и пороговые значения. Значки информации поясняют функции. Диагностика по умолчанию выключена. |

При первом запуске интерфейс Earthworks отображается на английском языке. Начальная ширина редактора участка составляет 500 пикселей интерфейса, минимальная - 420, если позволяет экран. Действия с шаблонами и раскрываемый предпросмотр расположены под списком.

Shift+перетаскивание внутри полностью заданного редактируемого участка перемещает его, Ctrl+колесо мыши поворачивает участок на 5° за один шаг колеса вокруг выбранной точки вращения. При размещении на карте эта же комбинация поворачивает шаблоны участков и проектов, а также прямые копии участков вокруг общей опорной точки. Прокрутка вверх увеличивает угол, вниз уменьшает его. Без Ctrl колесо управляет масштабом камеры. Alt остаётся доступной для управления камерой игры. Точный числовой ввод угла остаётся доступным. Исходные ограничения уклона: "Нет" (без ограничения данной настройкой), "Дороги" (16 %), "Базовая игра" (75,36 %, или 37°). Исходные правила планирования и перекрытия сохраняются.

Минус и плюс в числовых полях изменяют уклон между точками, продольный и поперечный уклоны на 0,1 процентного пункта или 0,1 градуса. Индивидуальные уклоны откосов изменяются на 1 процентный пункт или 0,1 градуса. Длина и ширина изменяются на 1 м, ориентация и углы поворота в редакторе размеров и библиотеке шаблонов на 1 градус. Точные значения по-прежнему можно вводить вручную. Изменения уклонов и размеров вносятся в план только при нажатии соответствующей кнопки применения.

При размещении шаблона или прямой копии участка на карте открытые окна Earthworks временно сворачиваются до заголовков. Успешный щелчок по карте или Escape завершает выбор и восстанавливает прежний вид. Окна, свёрнутые вручную, остаются свёрнутыми. При смене участка действуют обычные правила его редакторов. Минимальный размер окна настроек составляет 440 × 300 пикселей интерфейса, если позволяет экран. Маркер изменения размера расположен в левом нижнем углу, содержимое можно прокручивать. Положение и размер сохраняются, сброс расположения окон восстанавливает значения по умолчанию.

### Примеры

- **Уклон 3 %:** горизонтальное расстояние 100 м, исходная отметка 20 м. При +3 % конечная отметка равна 23 м (около +1,718°). При обратном направлении меняется знак уклона.
- **Дорожная насыпь:** прямоугольник 200 × 30 м, опорная отметка 30 м, направление вдоль стороны 200 м, продольный уклон +3 %, поперечный 0 %. Отметка дальнего конца 36 м; поперёк верхняя площадка горизонтальна. L=0 и T=0 задают горизонтальную проектную плоскость. Индивидуальные откосы занимают место внутри участка; фактическая ширина верхней площадки зависит от рельефа.
- **Относительное размещение шаблона:** исходная опорная отметка 30 м, исходный рельеф 27 м, новый рельеф 45 м. Новая опорная отметка 48 м; остальные отметки сохраняют разность высот относительно неё.

### Личные шаблоны и резервные копии

После обновления один раз откройте библиотеку шаблонов. При необходимости старые шаблоны из известных папок плагинов копируются в `%LOCALAPPDATA%\EarthworksPlanning\Blueprints` (`Sites` и `Projects`). Исходные файлы сохраняются. Одинаковые одноимённые файлы пропускаются; при различном содержимом используется свободное имя с номером. Пустая папка `.migration-v1-complete` отмечает завершённый перенос. Не удаляйте её при обычном использовании. Команда "Открыть папку шаблонов" открывает текущую папку; "Обновить библиотеку" считывает файлы, добавленные извне. Автоматического облачного резервного копирования нет. Отдельно сохраняйте копии `Blueprints`, `%LOCALAPPDATA%\EarthworksPlanning\settings.ini` и сохранений игры.

### Известные ограничения и помощь

- Земляные работы не расходуют деньги, топливо или добытый щебень. Хранение топлива и заправка на базах не реализованы; видимый бак декоративный.
- Возможны естественные отклонения из-за сетки и округления. Проектный уклон не гарантирует возможность строительства дорог или путей. Автоматической оптимизации ширины верхней площадки нет. Сечения необязательны; для обычных работ измерять профиль не требуется.
- При инициализации зданий в журнале игры могут появляться три сообщения `Failed to open ..._native_en.txt\building.ini`. Немецкие названия зданий подтверждены при сохранённых регистрациях текстов. В наблюдавшихся сеансах нарушений работы не обнаружено; точная внутренняя причина не установлена. Регистрации сохранены, сообщения не подавляются. Игровые проверки названий в английском и русском клиентах не проводились.
- При реальных ошибках загрузки, сохранения, перехватов или рельефа проверьте журналы игры и загрузчика. Каждый нативный перехват проверяет сигнатуру цели; при неудаче соответствующий перехват остаётся отключённым. Сообщите версии мода, игры, загрузчика и шаги воспроизведения. Перед проверками сохраните резервную копию сохранения игры.

## Source, authorship and licences / Quellen und Lizenzen / Исходный код и лицензии

- Original Earthworks developer and Workshop owner: NavySeal. The original item and ownership are retained.
- Original project repository: [NavySeal5/wrsr-Earthworks](https://github.com/NavySeal5/wrsr-Earthworks). This link identifies the original project, not proof that the version documented above has already been published there. Corresponding source for a distributed version must be made available under its licence.
- Earthworks plugin and adapted runtime code: GPL-3.0-only. Dear ImGui: MIT. See `THIRD_PARTY_NOTICES.md`, `LICENSES/GPL-3.0.txt` and `LICENSES/Dear-ImGui-MIT.txt` in the root of the repository or the regular Workshop package.
- AI tools assisted software development, debugging and documentation. Actual in-game tests were performed by people, not by AI.
