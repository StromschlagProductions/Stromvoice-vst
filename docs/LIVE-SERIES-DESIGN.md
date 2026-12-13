# LIVE SERIES · Designsystem 1.1

Verbindlich für **Stromclip, Stromvoice und Stromfinal**. Plugin-Auswahl, Metadaten, Bundle-/Dateinamen und Downloads verwenden diese normale Schreibweise. Innerhalb des GUI darf der Produktname weiterhin als STROMCLIP, STROMVOICE bzw. STROMFINAL gesetzt werden. Bestehende technische IDs werden bei rein visuellen Änderungen niemals neu vergeben.

Die goldene und gedämpft grüne Farbgebung bleibt unverändert. Das originale Herstellerlogo bleibt eine eigenständige Marke neben dem Produktsymbol. Bei vorhandenem Original-Logo entfällt ein zusätzlicher ausgeschriebener Herstellerschriftzug im Kopf.

| Rolle | HEX | Verwendung |
|---|---|---|
| Gehäuse | #15191E | Grundfläche |
| Display | #090D11 | Signalmonitor und Statusfelder |
| Bedienelement | #272D34 | Knöpfe, Taster und inaktive Balken |
| Gold | #E0AA5A | Position, Produktsymbol, Ceiling |
| Aktive Auswahl | #76542C | Auswahlflächen künftiger Serienprodukte |
| Signalgrün | #77C4A2 | Ausgangshüllkurve |
| Statusgrün | #79D5A0 | Latenzstatus |
| Dynamik / Clip | #D6A057 | Aktivitätswert und Balken |
| Sekundärtext | #AAB4BE | Einheiten und Erläuterung |
| Haupttext | #EEEEEE | Produktname und Bedienelemente |
| Rahmen | #39434D | Trennung, Displayraster, Kanten |
| Analoge Fläche | #C6B99B | Reserve für künftige analoge Instrumente |
| Eingang Graublau | #8296A8 | Eingangshüllkurve; ergänzende Serienfarbe |


## Kompakte Grundfläche und Header

Stromclip 0.2: 660 × 660 statt 900 × 660 logische Pixel (26,7 % schmaler, gleiche Höhe). Kein horizontales Stauchen: Monitor, Regler, Aktivität und Status wurden neu angeordnet. Außenabstand 24 px, Displayradius 9 px, Rahmen 1 px.

Kopf bis y=132: unverändertes 85-px-Herstellerlogo links; goldenes audio-waveform-Symbol und 38-px-Produkttitel höher angeordnet und auf die vertikale Logomitte ausgerichtet. Rechts gut lesbarer Zero-Latency-Status. Kein redundanter Herstellertext oberhalb des Titels. Untertitel 14 px. Fußzeile nur LIVE SERIES, DEV-Version und Format; keine zusätzliche Herstellernennung.

Monitor y=144…378, darunter zwei Drehregler und rechts Clip Activity. Maximalwert und RESET y=580…625, Fußzeile ab y=631. Der Monitor benötigt keine volle Breitwanddarstellung. Eingang bleibt Graublau, Ausgang Grün, positive/negative Ceiling Gold. Bei niedriger Ceiling halten kurze goldene Hinweislinien die +/−-Zeichen getrennt und lesbar.

## Lesbarkeit

Funktionale Beschriftungen grundsätzlich 14–15 logische Pixel bei Standardgröße, Monitorlegende/Einheiten mindestens 13, sekundäre technische Hinweise und Footer 12,5. Zahlenfelder der Regler 18 px, RESET 18 px, Maximalwert 26 px, Clip-Aktivität bis 54 px. Bei extrem langen Aktivitätszahlen wird nur dieser Zahlenwert passend verkleinert. Keine automatische Verkleinerung aller Labels, um ein ungeeignetes Layout zu kaschieren.

Serifenlose native Schrift, Hauptwerte mit hohem Kontrast. Textfelder bleiben direkt editierbar, Doppelklick auf einen Regler setzt 0 dB. Tastatur- und Hostgesten bleiben über die JUCE-Attachments erhalten. Große Lesbarkeit ist schon bei 100 % erforderlich; Zoom ergänzt sie.

## Freie Skalierung und Bildschirm-/DPI-Verhalten

Alle LIVE SERIES-Oberflächen sind über einen sichtbaren Griff frei und proportional skalierbar. Seitenverhältnis verbindlich; Inhalte werden gemeinsam skaliert, nicht nur Fenster oder einzelne Schriftgrößen. Stromclip 0.2 verwendet 75–200 % (495–1320 Pixel). Die größere Mindestskalierung gegenüber den 50 % älterer Produkte ist eine bewusste Lesbarkeitsentscheidung.

Eigene Inhaltsfläche mit gleichmäßigem AffineTransform, unangetastete Host-Skalierung, Vektor-/Schriftrendering in Zielauflösung. Fenstergröße als Nichtparameterzustand speichern, bei erneutem Öffnen und Projekt-Recall wiederherstellen und auf kleinere logische Arbeitsflächen begrenzen. Der native Resize-Griff bleibt logisch 18 px groß und wird durch die OS-/Host-DPI-Skalierung mit abgebildet. Das originale Logo wird nicht ersetzt oder nachgezeichnet; seine Rasterauflösung bleibt erhalten.

## Gemeinsame Produktsymbole und Komponenten

| Produkt | Lucide-Bezug |
|---|---|
| Stromclip | audio-waveform |
| Stromvoice | mic |
| Stromfinal | sliders-horizontal |

Symbole bleiben Gold und ersetzen niemals das Herstellerlogo. ISC-Lizenz in Assets/LUCIDE-LICENSE beibehalten. In Stromclip sind nur das zugehörige Produktsymbol und seine zwei Klangregler sichtbar.

Source/LiveSeries.h zentralisiert Palette, Schriftrollen, Caption-Datensätze, Panels, Rotary-Look und Resize-Griff. Source/EditorGeometry.h definiert Grundmaß, Grenzen und Bildschirm-Fitting. Die Audio-Engine ist davon unabhängig. Die tatsächlichen Caption-Rechtecke und verwendeten Schriftmaße dienen zugleich den GUI-Prüfungen auf Überlappungen und abgeschnittene Texte. Künftige Produkte übernehmen die Regeln, nicht zwangsläufig das quadratische Stromclip-Layout.
