<div align="center">

# 🚏 Busanzeige

**Die Mini-Haltestelle für den Schreibtisch.**<br>
Live-Abfahrten im Aussehen der echten Anzeigetafeln, und jede wird von ihrem Fahrzeug abgeholt.

[![Neueste Version](https://img.shields.io/github/v/release/dragonXXP/busanzeige?style=for-the-badge&label=Firmware&color=a0302c)](https://github.com/dragonXXP/busanzeige/releases/latest) [![Lizenz GPLv3](https://img.shields.io/github/license/dragonXXP/busanzeige?style=for-the-badge&label=Lizenz&color=1d1e20)](LICENSE) [![Fork von FelixGaebler/busanzeige](https://img.shields.io/badge/Fork%20von-FelixGaebler%2Fbusanzeige-5b6770?style=for-the-badge&logo=github&logoColor=white)](https://github.com/FelixGaebler/busanzeige)

<img src="docs/bilder/animation.gif" alt="Eine Stadtbahn fährt ein, öffnet die Türen und nimmt die oberste Abfahrt mit, die anderen rücken nach" width="640">

<sub>Aufnahme aus dem Simulator: echte Abfahrten, echte Firmware</sub>

</div>

<br>

<table>
<tr>
<td width="33%" valign="top">

### ⏱️ Live statt Fahrplan
Minuten bis zur Abfahrt, Verspätung und Ausfälle direkt sichtbar. Alle 15 Sekunden frisch.

</td>
<td width="33%" valign="top">

### 🟠 Wie an der Haltestelle
Dreizehn Verkehrsnetze, jedes sieht aus wie seine echten Tafeln: Bildschirm, E-Paper, LCD oder LED-Punkte.

</td>
<td width="33%" valign="top">

### 🚋 Dein Zug kommt wirklich
57 Fahrzeuge als Pixelbild. Das passende fährt ein, öffnet die Türen und nimmt die Abfahrt mit.

</td>
</tr>
<tr>
<td valign="top">

### 📱 Einrichtung im Browser
Haltestelle suchen, Linien antippen, fertig. Mit Live-Vorschau, ohne App, ohne Konto.

</td>
<td valign="top">

### 🚶 Kennt deinen Fußweg
„Los!“ erscheint, wenn du losgehen musst. Was nicht mehr zu schaffen ist, verschwindet.

</td>
<td valign="top">

### 🧩 Deine Linien
Bis zu vier Haltestellen, frei wählbare Linien und Richtungen oder einfach alles ab einem Gleis.

</td>
</tr>
<tr>
<td valign="top">

### 🌙 Nachtmodus
Im eingestellten Zeitraum dunkler oder ganz aus. Ein Tipp weckt die Anzeige.

</td>
<td valign="top">

### 🔄 Immer aktuell
Neue Funktionen und Verkehrsnetze kommen automatisch über das Internet.

</td>
<td valign="top">

### 🔧 Offen
Die komplette Firmware liegt hier. Sie läuft auf dem ESP32-2432S028R mit 2,8"-Touch-Bildschirm.

</td>
</tr>
</table>

## 🗺️ Unterstützte Verkehrsnetze

![Die zwanzig Designs: Bildschirme, E-Paper, LCD und LED-Tafeln der dreizehn Netze](docs/bilder/netze.png)

| Region | Netz in der Einrichtung |
|---|---|
| Baden-Württemberg | KVV Karlsruhe |
| Berlin und Brandenburg | BVG Berlin (Daten vom VBB) |
| Hamburg | HVV Hamburg |
| Schleswig-Holstein | KVG Kiel, SVG Sylt (Daten von NAH.SH, gilt landesweit) |
| Rhein-Ruhr | VRR, Ruhrbahn Essen, RSVG Rhein-Sieg |
| Sachsen | DVB Dresden, VVO Oberelbe, CVAG Chemnitz |
| Thüringen | EVAG Erfurt, JNV Jena |

Die Designs sind nach Fotos echter Tafeln gezeichnet, nur für Sylt fand sich keines. Hat ein Netz Bildschirme, sind sie voreingestellt, sonst die LED-Tafel. Welche es waren und wo es Kompromisse gibt, steht in [docs/anzeigen.md](docs/anzeigen.md). Offiziell sind sie nicht.

> [!TIP]
> Deine Region fehlt? Viele Netze lassen sich mit einer Zeile ergänzen, siehe [Neues Netz hinzufügen](#-für-entwickler).

## 🛠️ Einrichtung in vier Schritten

1. **WLAN wählen:** Einschalten, Netzwerk antippen, Passwort eintippen, OK.
2. **Code scannen:** Es erscheint ein QR-Code mit der Adresse. Später steht er in der Info-Ansicht: oben auf die Titelzeile tippen.
3. **Seite öffnen:** Der Code führt zu `http://<ip>/`. In vielen Netzen geht auch `http://busanzeige.local/`.
4. **Haltestelle einstellen:** Verkehrsnetz wählen, Haltestelle suchen, Linien antippen oder „Alle Abfahrten“ wählen, speichern.

## 👀 Was die Anzeige bedeutet

| Anzeige | Bedeutung |
|---|---|
| **Minuten** | bis zur Abfahrt, Verspätung schon eingerechnet. Ab einer Stunde steht dort die Uhrzeit |
| **+N** | Die Fahrt ist N Minuten später als geplant |
| Blasse Minuten | Keine Echtzeit für diese Fahrt, angezeigt wird die Fahrplanzeit |
| **„Los!“** | Jetzt losgehen, dann passt der Fußweg |
| Farbiger Streifen links | Gehört zu dieser Haltestelle |
| „fällt aus“ | Die Fahrt fällt aus |
| „offline“ / „veraltet“ oben | Das WLAN ist weg, oder seit 2 Minuten kam nichts Neues. Alle Minuten werden dann blass |

| Tippen auf | Wirkung |
|---|---|
| Zeilen | spätere Abfahrten, nach 10 s wieder die nächsten |
| Titelzeile (oberer Rand) | Info: QR-Code, WLAN, Helligkeit, „WLAN ändern“, „Passwort weg“ |
| dunklen Bildschirm in der Nacht | weckt ihn für 30 s |

## 📱 Einstellungen im Browser

![Einstellungsseite mit Live-Vorschau](docs/bilder/einstellungen.jpg)

Die Vorschau malt die Anzeige selbst, mit denselben Daten und demselben Code wie der Bildschirm. Änderungen gelten erst nach „Speichern“.

- **Abfahrten:** je Haltestelle einzelne Linien, auch nur in eine Richtung, oder „Alle Abfahrten“, wahlweise in alle Richtungen oder nur von bestimmten Gleisen und Steigen.
- **Design:** Ein Bild zeigt jede Bauart, die es in deinem Netz gibt, in Karlsruhe etwa den Bildschirm der U-Bahnhöfe und die LED-Tafel von der Straße. Darunter stehen die Designs der anderen Städte und der klassische Look in Rot und Creme. Hell, dunkel oder nur nachts dunkel.
- **Farben:** Zeile in der Vorschau antippen. Linie und Haltestelle lassen sich einzeln färben, ★ stellt die offizielle Farbe wieder her. LED-Tafeln zeigen Liniennummern ohne Farbe, außer du gibst einer Linie selbst eine.
- **Größe:** 3 bis 8 Zeilen und sechs Schriftgrößen. Spalten an den blauen Punkten in der Vorschau ziehen, Doppelklick stellt auf automatisch.
- **Fußweg je Haltestelle:** Was zu Fuß nicht mehr zu schaffen ist, verschwindet oder wird auf Wunsch blass.
- **Nachtmodus:** Zeitraum und Helligkeit wählbar, auch ganz aus.
- **Ziele kürzen:** Die eigene Stadt fällt weg, aus „Erfurt, Messe“ wird „Messe“. Weitere Wörter sind möglich: Mit „Hamburg“ wird aus „Hamburg Airport“ „Airport“.
- **Sichern:** Einstellungen als Datei herunterladen und wieder laden.
- **Überraschungen:** Vom 23. Dezember bis 11. Januar liegt Schnee auf der Titelzeile. Und dann sind da noch ein paar, die hier nicht verraten werden. Alles mit einem Schalter abschaltbar.

![Zwei Haltestellen mit Fußweg, bei Nacht, LED-Tafel mit eigenen Linienfarben, drei Zeilen, acht Zeilen mit Schnee, klassischer Look](docs/bilder/varianten.png)

<details>
<summary><b>Passwort für die Seite</b></summary>

Ohne Passwort kann jeder im WLAN die Anzeige umstellen. Unter „Gerät“ lässt sich eines setzen. Auf dem Gerät liegt nur ein gesalzener Hash, nach fünf Fehlversuchen gibt es eine Pause, und andere Webseiten können keine Einstellungen verschicken.

Grenzen: Die Seite läuft über HTTP. Wer im selben WLAN mitlesen kann, sieht das Passwort beim Anmelden. Also keines nehmen, das auch woanders gilt. Wer am Gerät steht, kann es über die Info-Ansicht entfernen. So kommt man auch zurück, wenn es vergessen ist.

</details>

## 🚋 Fahrzeuge und Animationen

![Die 57 Fahrzeuge](docs/bilder/fahrzeuge.png)

- **Fahrzeug holt jede Abfahrt ab:** Es fährt ein, öffnet die Türen, jemand steigt ein, und es nimmt die Zeile mit. Es kommt in jeder Zeile und immer, wenn eine Abfahrt verschwindet, auch wenn sie zu Fuß nicht mehr zu schaffen ist. Nur ausfallende Fahrten holt niemand ab. „Ausprobieren“ zeigt es sofort.
- **Weiche Übergänge:** Zeilen rücken auf, Seiten schieben sich, Minuten rollen weiter, die Helligkeit blendet über.
- **Lange Ziele gleiten hin und her:** Sie behalten ihre Größe. Ausgeschaltet werden sie kleiner und dann gekürzt.

Alles einzeln abschaltbar, ohne sie springt die Anzeige einfach um.

Welches Fahrzeug kommt, hängt von Linie, Betreiber und Verkehrsmittel ab. In Karlsruhe ist es je Linie festgelegt ([Straßenbahn](https://de.wikipedia.org/wiki/Straßenbahn_Karlsruhe), [Stadtbahn](https://de.wikipedia.org/wiki/Stadtbahn_Karlsruhe), Stand Dezember 2026). Fahren auf einer Linie mehrere Typen, kommt der häufigste, denn welcher Wagen gerade unterwegs ist, melden die Netze nicht. Passt es nicht: Zeile in der Vorschau antippen und ein anderes wählen. Den TramTrain (TT-NF/2S) gibt es nur so, er ist noch keiner Linie zugeordnet. Die Bilder sind selbst gezeichnet, nach Fotos und mit den Farben von Ende 2026, und nicht offiziell.

---

## 💻 Für Entwickler

Gebaut mit [PlatformIO](https://platformio.org) (Arduino-Framework). Bibliotheken: TFT_eSPI, U8g2_for_TFT_eSPI, XPT2046_Touchscreen, ArduinoJson.

### Flashen und testen

```bash
pio test -e native            # Tests auf dem Rechner (braucht gcc, unter Windows z. B. MinGW-w64)
pio run -e sim -t exec        # Simulator
pio run -e cyd -t upload      # per USB auf die Platine
pio device monitor            # serielle Ausgabe
```

Die erste Installation läuft per USB, danach kommen Updates übers Internet. PlatformIO legt sein Programm hier ab:

- macOS, Linux: `~/.platformio/penv/bin/pio` (die Homebrew-`pio` läuft mit Python 3.15, die ESP32-Plattform braucht höchstens 3.14)
- Windows (PowerShell): `& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe"`, einmalig vorher `$env:PYTHONUTF8 = 1`

### Simulator (ohne Platine)

![Links die Haltestelle, rechts die Einstellungsseite im Handy](docs/bilder/simulator.jpg)

<http://localhost:8032/sim> zeigt links die Haltestelle (Klick auf den Bildschirm = Touch), rechts die Einstellungsseite im Handy. Es läuft der echte Code aus `src/` mit echten Abfahrten. Beim ersten Start ein WLAN antippen, jedes Passwort passt.

- Einstellungen liegen in `.pio/sim-nvs.json`. Datei löschen = frisch geflashtes Gerät.
- Mit der Umgebungsvariable `SIM_PORT=8033` läuft ein zweiter daneben, mit eigenen Einstellungen.
- Der simulierte Bildschirm verhält sich wie die aktuellen Platinen: Ohne „Farben umkehren“ erscheint ein Negativ.
- Nicht simuliert: Updates (melden immer „aktuell“), Touch-Kalibrierung, echtes WLAN, Speicherverbrauch und Geschwindigkeit des ESP32. Vor einem Release also kurz auf einer Platine prüfen.

<details>
<summary><b>Aufbau des Codes</b></summary>

| Ordner | Inhalt |
|---|---|
| `lib/busdata/` | alles ohne Hardware: Parser, Einstellungen, Zeilen, Farben, Anmeldung. Mit Tests. |
| `lib/busdata/themes.cpp` | die Designs: Farben, Schrift, Überschriften und Wortlaut je Netz |
| `lib/busdata/vehicles.cpp` | die Fahrzeuge: wer welche Linie fährt, Baupläne und Farben |
| `lib/busdata/surprise.cpp`, `src/show.cpp` | die Überraschungen: wann und wie. Wer sich überraschen lassen will, liest dort nicht nach |
| `src/fetcher.cpp`, `src/net.cpp` | Abfragen in einem eigenen Task, eine dauerhafte TLS-Verbindung |
| `src/display.cpp` | malt die Anzeige in Streifen, für Bildschirm und Web-Vorschau, und schickt nur geänderte Felder zum Bildschirm |
| `src/stage.cpp` | die Übergänge von einer Anzeige zur nächsten, auch das Fahrzeug |
| `src/web.cpp`, `src/web_page.h` | Webserver und Seiten |
| `sim/` | Ersatz für die Hardware auf dem Rechner |
| `tools/dotfont.txt` | die LED-Schrift, als Text gezeichnet; `tools/gen_dotfont.py` macht Code daraus |
| `tools/gen_design_pictures.py` | die Bilder für die Auswahl der Designs, gezeichnet vom Simulator; nach jeder Änderung an einem Design neu erzeugen |

</details>

<details>
<summary><b>Neues Netz hinzufügen</b></summary>

Eine Zeile in [providers.cpp](lib/busdata/providers.cpp), ein Design mit derselben ID in [themes.cpp](lib/busdata/themes.cpp), dessen Bild mit [tools/gen_design_pictures.py](tools/gen_design_pictures.py), dann ein Release. Ein Test prüft, dass jedes Netz ein Design hat.

- **EFA** (z. B. VRR, VVO, KVV): nur die Adresse des EFA-Servers.
- **HAFAS** (z. B. NAH.SH, VBB): zusätzlich die Zugangsdaten (ver, client, aid). Die Werte stehen z. B. in den Profilen von [hafas-client](https://github.com/public-transport/hafas-client).

**Linienfarben** stammen aus [Traewelling/line-colors](https://github.com/Traewelling/line-colors) (CC0). Auffrischen: siehe [tools/gen_line_colors.py](tools/gen_line_colors.py). Für die Chemnitzer Straßenbahn und für Sylt gibt es dort keine Farben, diese Linien bekommen die Hausfarbe.

</details>

<details>
<summary><b>Woher die Daten kommen</b></summary>

| Netz | Protokoll | Quelle |
|---|---|---|
| KVG Kiel, SVG Sylt, HVV Hamburg | HAFAS | NAH.SH, inoffizieller App-Schlüssel wie in [hafas-client](https://github.com/public-transport/hafas-client) |
| EVAG Erfurt, JNV Jena | HAFAS | VMT, Schlüssel der Fahrplanauskunft der EVAG |
| BVG Berlin | HAFAS | VBB, Schlüssel der Web-App |
| CVAG Chemnitz, DVB Dresden, VVO Oberelbe | EFA | `efa.vvo-online.de`, ohne Schlüssel |
| VRR, Ruhrbahn Essen, RSVG Rhein-Sieg | EFA | `efa.vrr.de`, ohne Schlüssel |
| KVV Karlsruhe | EFA | `projekte.kvv-efa.de`, ohne Schlüssel |

Funktioniert ein HAFAS-Netz nicht mehr, hat sich wahrscheinlich der Schlüssel geändert: `hafasAuth` in [lib/busdata/providers.cpp](lib/busdata/providers.cpp) mit dem aktuellen Profil vergleichen. EFA-Echtzeit mehr als 120 min nach Plan gilt als Datenfehler und wird verworfen.

**So aktuell sind sie:** Abgefragt wird alle 15 s, solange in der nächsten Viertelstunde etwas fährt, sonst alle 30 s. Ab drei Haltestellen sind es mindestens 8 s je Haltestelle, bei Fehlern und ausgeschaltetem Bildschirm deutlich mehr. Schneller lohnt sich nicht: Der KVV ändert seine Prognosen etwa alle 15 bis 30 s und hat bei Abfragen alle 5 s keine Verbindung mehr angenommen.

</details>

<details>
<summary><b>Updates</b></summary>

- Das Gerät prüft täglich zwischen 3 und 4 Uhr `releases/latest/download/manifest.json` dieses Repos, außerdem über „Nach Updates suchen“ auf der Einstellungsseite. Selbst gebaute Versionen (`0.0-dev`) aktualisieren sich nur über den Knopf.
- Die Firmware wird per HTTPS mit Zertifikatsprüfung geladen (Mozilla-Root-Zertifikate in [data/cert/](data/cert/)) und per MD5 geprüft. Ein abgebrochener Download ändert nichts.
- Startet eine neue Version dreimal neu, bevor sie Abfahrten geladen, die WLAN-Einrichtung gezeigt oder 90 s durchgehalten hat, bootet das Gerät die vorherige Version. Diese Versionsnummer installiert es danach nie wieder, also für jede Korrektur eine neue Nummer vergeben.
- Haltestellen bleiben auch nach einem Rückfall auf Version 1.20 oder älter erhalten, denn das Aussehen liegt getrennt davon.

**Release veröffentlichen:** auf `main`, alles gepusht, dann `tools/release.sh 1.21`. Versionsnummern haben zwei Teile (X.Y), der zweite zählt einfach hoch. Das Skript prüft das und pusht nur den Tag. GitHub ([.github/workflows/release.yml](.github/workflows/release.yml)) führt die Tests aus, baut die Firmware aus genau diesem Tag, erzeugt `manifest.json` und erstellt das Release. Tags, die nicht auf `main` liegen, werden abgelehnt. In einem Fork müssen Workflows einmal unter „Actions“ eingeschaltet werden, und `MANIFEST_URL` in [src/ota.cpp](src/ota.cpp) muss auf den Fork zeigen.

**Vor der Weitergabe oder einem Umzug:** unter `http://<ip>/dev` „WLAN löschen“. Haltestellen, Aussehen und Passwort bleiben, beim nächsten Start erscheint die WLAN-Liste.

**Zertifikate erneuern** (alle paar Jahre): `https://curl.se/ca/cacert.pem` laden, `python tools/gen_crt_bundle.py -i cacert.pem` ausführen und die erzeugte `x509_crt_bundle` als `data/cert/x509_crt_bundle.bin` einchecken.

</details>

<details>
<summary><b>Hardware-Varianten und Fehlersuche</b></summary>

- **Läuft etwas nicht flüssig:** unter `http://<ip>/dev` „Eine Minute messen“. Das Display lässt es schneien, schickt Fahrzeuge und lädt nach jedem neue Abfahrten. Danach steht oben im Titel, wie lange das Bild höchstens stehen geblieben ist. Einzelheiten zeigen die Seite und `/api/state`.
- **Anzeige wie ein Negativ** (CYD-Variante mit zwei USB-Buchsen): unter `http://<ip>/dev` „Farben umkehren“ einschalten. Das wird pro Gerät gespeichert und korrigiert auch die blassen Farben dieser Variante.
- **Bild gespiegelt:** in `platformio.ini` `-DILI9341_2_DRIVER` durch `-DST7789_DRIVER` ersetzen.
- **Touch versetzt:** `RAW_*`-Werte in [src/touch.cpp](src/touch.cpp) anpassen. Der Serial-Monitor zeigt bei jedem Tippen die Rohwerte.

</details>

## 📄 Lizenz und Herkunft

[GNU General Public License v3](LICENSE), wie das Original. Du darfst die Firmware nutzen, verändern und weitergeben. Wer sie weitergibt oder Geräte damit verkauft, muss den vollständigen Quellcode unter derselben Lizenz mitliefern.

- **Grundlage:** [busanzeige](https://github.com/FelixGaebler/busanzeige) von Felix Gaebler, auch das Gerät und der Aufbau dieser Seite. Seit dem 24. Dezember 2026 verändert und erweitert von dragonXXP. Was genau von wem stammt, zeigt der [Git-Verlauf](https://github.com/dragonXXP/busanzeige/commits/main). Geräte mit dieser Firmware laden ihre Updates von hier.
- **QR-Codes:** [QR Code generator](https://www.nayuki.io/page/qr-code-generator-library) von Project Nayuki (MIT), in `lib/qrcodegen/`.
- **Zertifikatswerkzeug** `tools/gen_crt_bundle.py`: Espressif (Apache 2.0).
- **Linienfarben:** [Traewelling/line-colors](https://github.com/Traewelling/line-colors) (CC0).
