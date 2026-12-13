# Verbindliche Designreferenz

Endgültige Referenz: **Stromclip v1.0**, Commit **`1dbd5a908664a2178f76e49331c991c08dc03e85`**.
https://github.com/StromschlagProductions/Stromclip-vst/tree/v1.0

Bei Arbeitsbeginn am 13.12.2026 war noch kein v1.0-Tag vorhanden. Deshalb wurde zunächst der ausdrücklich vorgesehene Branch dev/0.2, Commit `512f9ade9d00251dc5214506bee32f968ddf3e37`, untersucht. Vor Auslieferung war v1.0 verfügbar; alle GUI-Grundlagen wurden gegen diesen Tag abgeglichen und dessen Änderungen übernommen. dev/0.1 diente nie als Referenz. Beide Referenz-Checkouts und sämtliche bestehenden Remote-Repositories bleiben unverändert.

## Direkt übernommen aus v1.0

- Source/LiveSeries.h: vollständige Palette, Typografie-Rollen, Caption- und Panel-API, Rotary-Look, Taster, Resize-Griff und ZeroLatencyBadge.
- Source/ProductTypography.h und .cpp sowie Assets/fonts/: unverändertes eingebettetes Selawik Bold 1.01, OFL-Lizenz und feste Herkunft. Keine OS-Ersatzschrift für den Produkttitel.
- Assets/stromschlag-logo.png und Assets/LUCIDE-LICENSE unverändert. Das Herstellerlogo ist bytegleich zum zuvor untersuchten dev/0.2.
- Assets/icons/mic.svg und ORIGIN.md: originales Lucide-Mikrofon. Nur die geladene SVG-Kopie wird für das Zeichnen auf Gold gesetzt; Quelldatei bleibt unverändert.
- docs/LIVE-SERIES-DESIGN.md, LIVE-SERIES-GUI-REUSE.md und PRODUKTTYPOGRAFIE.md als übernommene Referenzdokumentation. Deren Rechercheangaben stammen aus Stromclip; es werden dadurch keine eigenen Homepage-Änderungen oder neuen Recherchen behauptet.

EditorGeometry und Editor übernehmen die Inhaltsfläche mit AffineTransform, nativen Resize-Griff, festes Seitenverhältnis, 75–200 %, Größen-Recall und Bildschirm-Fitting. Die Audio-Engine bleibt eigenständig.

## Geometrie und eigene Inhalte

Stromvoice-Grundfläche 660 × 790, um drei gleich große Klangregler, Spektrum, Pegel und Kalibrierung ohne zu kleine Beschriftungen unterzubringen. Der Stromclip-v1.0-Header einschließlich ZeroLatencyBadge wird übernommen: gemeinsame Mittelachse y=67,5; Logo y=25/h=85, Titel y=35/h=65, Iconzentrum 67,5 und Badge y=35,5/h=64. Nur Produkttitel, Mikrofon und Untertitel sind produktspezifisch. Titel 38 px in echtem Selawik Bold; Funktionsbeschriftungen und Wertefelder bleiben bei ihren nativen Schriftrollen.

Input und Output sind kompakte editierbare Zahlenfelder. Der Goldverlauf zeigt die echte statische Filterübertragung einschließlich Low Cut; die dynamischen Reduktionen haben eigene dB-Anzeigen. Das Eingangs-Bandspektrum hat eine getrennte dBFS-Skala. Keine dekorativen Analysewerte.

Die Grundgröße ist auf 100 % gut lesbar, der Griff skaliert alle Inhalte proportional. Auf Bildschirmen unter der Mindestfläche von 495 × 593 plus Fensterrahmen können Betriebssystem/Host zusätzliche Einschränkungen verursachen. Die Mindestgröße wird nicht zugunsten unlesbarer Schrift unterschritten. Tatsächliche Screenshots und geometrische Textprüfungen stehen im Testprotokoll.

## Ergänzender Auftraggeber-Nachtrag

Die Fußzeile verwendet verbindlich `v0.1 DEV` mit kleinem vorangestelltem v. Dies ergänzt die übernommene v1.0-Referenz für die gesamte LIVE SERIES. Am veröffentlichten Stromclip-Release oder dessen Binärdateien werden keine Änderungen vorgenommen.
