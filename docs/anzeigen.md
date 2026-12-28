# Die Designs und ihre Vorbilder

Jedes Design ist nach Fotos echter Anzeigetafeln gezeichnet (Stand Dezember 2026). In den Netzen stehen oft mehrere Bauarten nebeneinander, hier ist die abgebildet, die auf den Fotos am häufigsten vorkam. Die Fotos selbst liegen nicht in diesem Repo, sie gehören den verlinkten Seiten.

| Design | Vorbild | Fotos |
|---|---|---|
| KVV Karlsruhe | Bildschirme im Stadtbahntunnel: roter Balken mit H, hellblaue Zeilen, farbige Linien | [meinstutensee.de](https://www.meinstutensee.de/2021/12/karlsruhe-eroeffnet-stadtbahntunnel/) |
| Karlsruhe (LED-Tafel) | Haltestellen an der Straße: schwarze Tafel, Name dünn in Weiß, Uhr und Abfahrten in Bernstein, „in 8 min“, keine Überschriften | [Wochenblatt](https://www.wochenblatt-reporter.de/karlsruhe/c-lokales/immer-noch-probleme-mit-den-anzeigetafeln-in-karlsruhe_a690060) |
| KVG Kiel | dunkelgraues Gehäuse, „Linie, Ziel, Abfahrt“ mit Strichen, orange Punkte, Linie direkt neben dem Ziel | [KVG](https://www.kvg-kiel.de/), [Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Anzeigetafel_Haltestelle_Dammstra%C3%9Fe.jpg) |
| HVV Hamburg | Busanzeiger im roten Gehäuse, Linie und Minuten fett, Ziel dünn | Bildagentur Alamy, „Kellinghusenstraße“ |
| CVAG Chemnitz | schwarze Tafel, hohe schmale Buchstaben, Uhr aus Punkten | [TAG24](https://www.tag24.de/chemnitz/chemnitzer-verkehrs-ag/chemnitz-cvag-hat-aerger-mit-ihren-anzeigetafeln-3373425), [Stadt Chemnitz](https://www.chemnitz.de/de/unsere-stadt/verkehr/bus-und-bahn/cvag) |
| DVB Dresden | gelber Balken, fette orange Punkte, Minuten nur als Zahl unter „in Min“ | [TAG24](https://www.tag24.de/dresden/lokales/nur-die-taxifahrer-hatten-einen-grund-zum-laecheln-so-lief-der-dvb-streiktag-in-dresden-3086108) |
| VVO Oberelbe | Säule am Busbahnhof Meißen: dunkelblauer Bildschirm, dünne weiße Schrift | [ST Mobility](https://st-mobility.de/de/case-study/zentraler-omnibusbahnhof-meissen/) |
| VRR (Düsseldorf) | alles aus Punkten, auch „LINIE, ZIEL, IN“ | [Düsseldorf aktuell](https://www.ddorf-aktuell.de/2024/11/13/duesseldorf-anzeigen-der-rheinbahn-wegen-stoerung-ohne-echtzeitinformationen/) |
| Bochum (LCD-Säule) | weiße Säule, graugrüne LCD-Zeilen mit dunklen Fugen, große Linie, kleines „min“ | [BOGESTRA](https://www.bogestra.de/) |
| Ruhrbahn | dunkelblaue Tafel mit weißem Namen, Punkte in Bernstein, keine Überschriften | [umwelttisch.de](https://www.umwelttisch.de/aktuelles/pro-bahn-ruhr-berichtet-ueber-erste-konkretisierungen-zum-essener-nahverkehrsplan/), [WDR](https://www1.wdr.de/nrw/ruhrgebiet/ruhrbahn-anzeigefehler100.html) |
| RSVG | Bildschirm in Blauviolett mit gelbgrüner fetter Schrift | [RSVG](https://www.rsvg.de/) |
| EVAG Erfurt | schwarze Tafel, fette rote Punkte, „1min“ ohne Lücke | [Thüringer Allgemeine](https://www.thueringer-allgemeine.de/regionen/erfurt/article237539787/Erfurter-Strassenbahn-Satzzeichen-laesst-Fahrgaeste-ueber-Abfahrtszeiten-raetseln.html) |
| JNV Jena | schwarze Tafel, weiße Punkte, fette Uhr | [OTZ](https://www.otz.de/lokales/jena/article408222691/geister-bahnen-angezeigt-das-sagt-der-nahverkehr-in-jena-zur-kritik.html), [Jenaer Nachrichten](https://www.jenaer-nachrichten.de/stadtleben/21858-haltestellen-in-jena-neue-anzeigetafeln-installiert) |
| BVG Berlin | DAISY: weiße Leiste mit „Linie, Ziel, Abfahrt in“, hohe schmale Buchstaben in Bernstein | Tagesspiegel |

## Kompromisse

- **SVG Sylt:** Von einer echten Abfahrtstafel fand sich kein Foto. Das Design nutzt die Farben der Webseite des Betreibers.
- **VRR:** Einen gemeinsamen Anzeiger gibt es nicht, jede Stadt hat eigene. Das Design zeigt Düsseldorf, für Bochum gibt es ein eigenes.
- **BVG:** Der Name der Haltestelle steht in Berlin unten. Hier steht er oben, weil dort auch die Uhr und die Tippfläche sind.
- **Karlsruhe:** Üblich sind zwei Bauarten, der Bildschirm aus den U-Bahnhöfen ist die Voreinstellung. Rollstuhl- und Wagenlängen-Symbole fehlen, ebenso die Laufschrift am unteren Rand.
- **Was echte Tafeln nicht können:** Verspätung in einer anderen Farbe, blasse Minuten ohne Echtzeit, „Los!“ und der farbige Streifen je Haltestelle sind Zutaten dieser Anzeige.

## Die Schrift

LED-Tafeln schreiben mit sieben Punkten Höhe und zwei Punkten Unterlänge. Diese Schrift ist in [tools/dotfont.txt](../tools/dotfont.txt) gezeichnet, `python tools/gen_dotfont.py` macht daraus Code. Für fette Tafeln bekommt jeder Punkt einen zweiten daneben, für Berlin und Chemnitz sind zwei Reihen doppelt. Ein Punkt ist zwei Pixel groß, damit passen 160 nebeneinander, etwa so viele wie auf einer echten Tafel.
