# Busanzeige (ESP32 „Cheap Yellow Display“)

Live-Abfahrten des Nahverkehrs auf dem ESP32-2432S028R (2,8", ILI9341, Touch), eingestellt im Browser. Dreizehn Verkehrsnetze, jedes mit eigenem Design und den offiziellen Linienfarben. Ist eine Abfahrt an der Reihe, holt das passende Fahrzeug sie ab. Updates kommen automatisch über GitHub-Releases.

![Ein Zug der S2 fährt ein, öffnet die Türen und nimmt die oberste Abfahrt mit, die anderen rücken nach](docs/bilder/animation.gif)

![Hell, dunkel, LED-Tafel, zwei Haltestellen mit Fußweg, drei und acht Zeilen](docs/bilder/varianten.png)

Dies ist ein Fork von [FelixGaebler/busanzeige](https://github.com/FelixGaebler/busanzeige), der Firmware der [Mini-Bushaltestelle auf Etsy](https://www.etsy.com/de/listing/4626160226/mini-bushaltestelle-digitale-opnv). Seit dem 24. Dezember 2026 wird sie hier von dragonXXP verändert und erweitert, siehe [Lizenz](#lizenz). Geräte mit dieser Firmware laden ihre Updates von hier.

## Erste Einrichtung

1. Einschalten. Es erscheint die WLAN-Liste. Netzwerk antippen, Passwort eintippen, OK.
2. Es erscheint ein QR-Code mit der Adresse. Später steht er in der Info-Ansicht: oben auf die Titelzeile tippen.
3. Code scannen oder `http://<ip>/` öffnen (in vielen Netzen geht auch `http://busanzeige.local/`).
4. Verkehrsnetz wählen, Haltestelle suchen, Linien antippen oder „Alle Abfahrten“ wählen, speichern.

Die erste Installation läuft per USB, danach kommen Updates übers Internet.

## Bedienen am Bildschirm

| Tippen auf | Wirkung |
|---|---|
| Zeilen | spätere Abfahrten, nach 10 s wieder die nächsten |
| Titelzeile (oberer Rand) | Info: QR-Code, WLAN, Helligkeit, „WLAN ändern“, „Passwort weg“ |
| dunklen Bildschirm in der Nacht | weckt ihn für 30 s |

## Was die Anzeige bedeutet

- **Große Zahl:** Minuten bis zur Abfahrt, Verspätung eingerechnet. Ab einer Stunde steht dort die Uhrzeit.
- **Rotes „+N“:** fährt N Minuten später als geplant.
- **Graue Minuten:** keine Echtzeitdaten, nur Fahrplan.
- **Grünes „Los!“:** Jetzt losgehen, dann passt der Fußweg.
- **Farbiger Streifen links:** gehört zu dieser Haltestelle.
- **„fällt aus“:** Die Fahrt fällt aus.
- **„offline“ / „veraltet“:** Das WLAN ist weg, oder seit 2 Minuten kam nichts Neues. Alle Minuten werden dann grau.

## Einstellungen im Browser

![Einstellungsseite mit Live-Vorschau](docs/bilder/einstellungen.jpg)

Die Vorschau malt die Anzeige selbst, mit denselben Daten und demselben Code wie der Bildschirm. Änderungen gelten erst nach „Speichern“.

- **Abfahrten:** je Haltestelle einzelne Linien, auch nur in eine Richtung, oder „Alle Abfahrten“, wahlweise in alle Richtungen oder nur von bestimmten Gleisen und Steigen.
- **Farben:** Zeile in der Vorschau antippen. Linie und Haltestelle lassen sich einzeln färben, ★ stellt die offizielle Farbe wieder her.
- **Spalten:** blaue Punkte in der Vorschau ziehen, Doppelklick stellt auf automatisch. Zeilenzahl (3 bis 8) und Schriftgröße haben eigene Regler.
- **Fußweg je Haltestelle:** Was zu Fuß nicht mehr zu schaffen ist, verschwindet oder wird auf Wunsch grau.
- **Design:** passend zum Verkehrsnetz, das eines anderen Netzes oder eine LED-Tafel. Hell, dunkel oder nur nachts dunkel.
- **Nachtmodus:** Zeitraum und Helligkeit wählbar, auch ganz aus.
- **Ziele kürzen:** Die eigene Stadt fällt weg, aus „Erfurt, Messe“ wird „Messe“. Weitere Wörter sind möglich: Mit „Hamburg“ wird aus „Hamburg Airport“ „Airport“.
- **Sichern:** Einstellungen als Datei herunterladen und wieder laden.
- Vom 24. bis 26. Dezember liegt Schnee auf der Titelzeile. Und dann sind da noch ein paar Überraschungen, die hier nicht verraten werden. Alles mit einem Schalter abschaltbar.

### Animationen

Alles einzeln abschaltbar, ohne sie springt die Anzeige wie früher.

- **Weiche Übergänge:** Zeilen rücken auf, Seiten schieben sich, Minuten rollen weiter, die Helligkeit blendet über.
- **Lange Ziele gleiten hin und her:** Sie behalten ihre Größe. Ausgeschaltet werden sie kleiner und dann gekürzt.
- **Fahrzeug holt jede Abfahrt ab:** Es fährt ein, öffnet die Türen, jemand steigt ein, und es nimmt die Zeile mit. Es kommt in jeder Zeile und immer, wenn eine Abfahrt verschwindet, auch wenn sie zu Fuß nicht mehr zu schaffen ist. Nur ausfallende Fahrten holt niemand ab. „Ausprobieren“ zeigt es sofort.

![Die 57 Fahrzeuge](docs/bilder/fahrzeuge.png)

Welches Fahrzeug kommt, hängt von Linie, Betreiber und Verkehrsmittel ab. In Karlsruhe ist es je Linie festgelegt ([Straßenbahn](https://de.wikipedia.org/wiki/Straßenbahn_Karlsruhe), [Stadtbahn](https://de.wikipedia.org/wiki/Stadtbahn_Karlsruhe), Stand Dezember 2026). Fahren auf einer Linie mehrere Typen, kommt der häufigste, denn welcher Wagen gerade unterwegs ist, melden die Netze nicht. Passt es nicht: Zeile in der Vorschau antippen und ein anderes wählen. Den TramTrain (TT-NF/2S) gibt es nur so, er ist noch keiner Linie zugeordnet. Die Bilder sind selbst gezeichnet, nach Fotos und mit den Farben von Ende 2026, und nicht offiziell.

### Passwort

Ohne Passwort kann jeder im WLAN die Anzeige umstellen. Unter „Gerät“ lässt sich eines setzen. Auf dem Gerät liegt nur ein gesalzener Hash, nach fünf Fehlversuchen gibt es eine Pause, und andere Webseiten können keine Einstellungen verschicken.

Grenzen: Die Seite läuft über HTTP. Wer im selben WLAN mitlesen kann, sieht das Passwort beim Anmelden. Also keines nehmen, das auch woanders gilt. Wer am Gerät steht, kann es über die Info-Ansicht entfernen. So kommt man auch zurück, wenn es vergessen ist.

## Verkehrsnetze

![Die Designs der dreizehn Netze](docs/bilder/netze.png)

| Netz | Protokoll | Quelle |
|---|---|---|
| KVG Kiel, SVG Sylt, HVV Hamburg | HAFAS | NAH.SH, inoffizieller App-Schlüssel wie in [hafas-client](https://github.com/public-transport/hafas-client) |
| EVAG Erfurt, JNV Jena | HAFAS | VMT, Schlüssel der Fahrplanauskunft der EVAG |
| BVG Berlin | HAFAS | VBB, Schlüssel der Web-App |
| CVAG Chemnitz, DVB Dresden, VVO Oberelbe | EFA | `efa.vvo-online.de`, ohne Schlüssel |
| VRR, Ruhrbahn Essen, RSVG Rhein-Sieg | EFA | `efa.vrr.de`, ohne Schlüssel |
| KVV Karlsruhe | EFA | `projekte.kvv-efa.de`, ohne Schlüssel |

Funktioniert ein HAFAS-Netz nicht mehr, hat sich wahrscheinlich der Schlüssel geändert: `hafasAuth` in [lib/busdata/providers.cpp](lib/busdata/providers.cpp) mit dem aktuellen Profil vergleichen. EFA-Echtzeit mehr als 120 min nach Plan gilt als Datenfehler und wird verworfen.

**So aktuell sind die Daten:** Abgefragt wird alle 15 s, solange in der nächsten Viertelstunde etwas fährt, sonst alle 30 s. Ab drei Haltestellen sind es mindestens 8 s je Haltestelle, bei Fehlern und ausgeschaltetem Bildschirm deutlich mehr. Schneller lohnt sich nicht: Der KVV ändert seine Prognosen etwa alle 15 bis 30 s und hat bei Abfragen alle 5 s keine Verbindung mehr angenommen.

**Neues Netz hinzufügen** (HAFAS oder EFA): eine Zeile in [providers.cpp](lib/busdata/providers.cpp), ein Design mit derselben ID in [themes.cpp](lib/busdata/themes.cpp), dann ein Release. Ein Test prüft, dass jedes Netz ein Design hat.

**Linienfarben** stammen aus [Traewelling/line-colors](https://github.com/Traewelling/line-colors) (CC0). Auffrischen: siehe [tools/gen_line_colors.py](tools/gen_line_colors.py). Für die Chemnitzer Straßenbahn und für Sylt gibt es dort keine Farben, diese Linien bekommen die Hausfarbe. Titelfarben sind den Webseiten und Logos der Betreiber nachempfunden, die Designs sind nicht offiziell.

## Entwickeln

[PlatformIO](https://platformio.org) legt sein Programm hier ab:

- macOS, Linux: `~/.platformio/penv/bin/pio` (die Homebrew-`pio` läuft mit Python 3.15, die ESP32-Plattform braucht ≤ 3.14)
- Windows (PowerShell): `& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe"`, einmalig vorher `$env:PYTHONUTF8 = 1`

```bash
pio test -e native            # Tests auf dem Rechner (braucht gcc, unter Windows z. B. MinGW-w64)
pio run -e sim -t exec        # Simulator
pio run -e cyd -t upload      # per USB flashen
pio device monitor
```

### Simulator

<http://localhost:8032/sim> zeigt links die Haltestelle (Klick auf den Bildschirm = Touch), rechts die Einstellungsseite im Handy. Es läuft der echte Code aus `src/` mit echten Abfahrten. Beim ersten Start ein WLAN antippen, jedes Passwort passt.

- Einstellungen liegen in `.pio/sim-nvs.json`. Datei löschen = frisch geflashtes Gerät.
- Mit der Umgebungsvariable `SIM_PORT=8033` läuft ein zweiter daneben, mit eigenen Einstellungen.
- Der simulierte Bildschirm verhält sich wie die aktuellen Platinen: Ohne „Farben umkehren“ erscheint ein Negativ.
- Nicht simuliert: Updates (melden immer „aktuell“), Touch-Kalibrierung, echtes WLAN, Speicherverbrauch und Geschwindigkeit des ESP32. Vor einem Release also weiterhin kurz auf einer Platine prüfen.

### Aufbau

| Ordner | Inhalt |
|---|---|
| `lib/busdata/` | alles ohne Hardware: Parser, Einstellungen, Zeilen, Farben, Anmeldung. Mit Tests. |
| `src/fetcher.cpp`, `src/net.cpp` | Abfragen in einem eigenen Task, eine dauerhafte TLS-Verbindung |
| `src/display.cpp` | malt die Anzeige in Streifen, für Bildschirm und Web-Vorschau, und schickt nur geänderte Felder zum Bildschirm |
| `src/stage.cpp` | die Übergänge von einer Anzeige zur nächsten, auch das Fahrzeug |
| `lib/busdata/surprise.cpp`, `src/show.cpp` | die Überraschungen: wann und wie. Wer sich überraschen lassen will, liest dort nicht nach |
| `lib/busdata/vehicles.cpp` | die Fahrzeuge: wer welche Linie fährt, Baupläne und Farben |
| `src/web.cpp`, `src/web_page.h` | Webserver und Seiten |
| `sim/` | Ersatz für die Hardware auf dem Rechner |

## Updates

- Das Gerät prüft täglich zwischen 3 und 4 Uhr `releases/latest/download/manifest.json` dieses Repos, außerdem über „Nach Updates suchen“ auf der Einstellungsseite. Selbst gebaute Versionen (`0.0-dev`) aktualisieren sich nur über den Knopf.
- Die Firmware wird per HTTPS mit Zertifikatsprüfung geladen (Mozilla-Root-Zertifikate in [data/cert/](data/cert/)) und per MD5 geprüft. Ein abgebrochener Download ändert nichts.
- Startet eine neue Version dreimal neu, bevor sie Abfahrten geladen, die WLAN-Einrichtung gezeigt oder 90 s durchgehalten hat, bootet das Gerät die vorherige Version. Diese Versionsnummer installiert es danach nie wieder, also für jede Korrektur eine neue Nummer vergeben.
- Haltestellen bleiben auch nach einem Rückfall auf Version 1.20 oder älter erhalten, denn das Aussehen liegt getrennt davon.

**Release veröffentlichen:** auf `main`, alles gepusht, dann `tools/release.sh 1.21`. Versionsnummern haben zwei Teile (X.Y), der zweite zählt einfach hoch. Das Skript prüft das und pusht nur den Tag. GitHub ([.github/workflows/release.yml](.github/workflows/release.yml)) führt die Tests aus, baut die Firmware aus genau diesem Tag, erzeugt `manifest.json` und erstellt das Release. Tags, die nicht auf `main` liegen, werden abgelehnt. In einem Fork müssen Workflows einmal unter „Actions“ eingeschaltet werden, und `MANIFEST_URL` in [src/ota.cpp](src/ota.cpp) muss auf den Fork zeigen.

**Vor der Weitergabe oder einem Umzug:** unter `http://<ip>/dev` „WLAN löschen“. Haltestellen, Aussehen und Passwort bleiben, beim nächsten Start erscheint die WLAN-Liste.

**Zertifikate erneuern** (alle paar Jahre): `https://curl.se/ca/cacert.pem` laden, `python tools/gen_crt_bundle.py -i cacert.pem` ausführen und die erzeugte `x509_crt_bundle` als `data/cert/x509_crt_bundle.bin` einchecken.

## Hardware-Anpassungen

- Läuft etwas nicht flüssig: unter `http://<ip>/dev` „Eine Minute messen“. Das Display lässt es schneien, schickt Fahrzeuge und lädt nach jedem neue Abfahrten; die längste Pause zwischen zwei Bildern steht danach im Titel, Einzelheiten auf der Seite und in `/api/state`.
- Anzeige wie ein Negativ (CYD-Variante mit zwei USB-Buchsen): unter `http://<ip>/dev` „Farben umkehren“ einschalten. Das wird pro Gerät gespeichert und korrigiert auch die blassen Farben dieser Variante.
- Bild gespiegelt: In `platformio.ini` `-DILI9341_2_DRIVER` durch `-DST7789_DRIVER` ersetzen.
- Touch versetzt: `RAW_*`-Werte in [src/touch.cpp](src/touch.cpp) anpassen. Der Serial-Monitor zeigt bei jedem Tippen die Rohwerte.

## Lizenz

[GNU General Public License v3](LICENSE), wie das Original. Du darfst die Firmware nutzen, verändern und weitergeben. Wer sie weitergibt oder Geräte damit verkauft, muss den vollständigen Quellcode unter derselben Lizenz mitliefern.

- Grundlage: [busanzeige](https://github.com/FelixGaebler/busanzeige) von Felix Gaebler. Änderungen seit dem 24. Dezember 2026: dragonXXP. Was genau von wem stammt, zeigt der [Git-Verlauf](https://github.com/dragonXXP/busanzeige/commits/main).
- QR-Codes: [QR Code generator](https://www.nayuki.io/page/qr-code-generator-library) von Project Nayuki (MIT), in `lib/qrcodegen/`.
- Zertifikatswerkzeug `tools/gen_crt_bundle.py`: Espressif (Apache 2.0).
- Linienfarben: [Traewelling/line-colors](https://github.com/Traewelling/line-colors) (CC0).
