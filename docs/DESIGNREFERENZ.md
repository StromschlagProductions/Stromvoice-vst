# Verbindliche Designreferenz

Am 13.12.2026 untersucht: StromschlagProductions/Stromclip-vst, Branch `dev/0.2`, Commit `512f9ade9d00251dc5214506bee32f968ddf3e37`. Zu diesem Zeitpunkt existiert kein Tag `v1.0`. `dev/0.1` wurde nicht als Referenz verwendet.

Direkt übernommen: Source/LiveSeries.h, Assets/stromschlag-logo.png und Assets/LUCIDE-LICENSE sowie docs/LIVE-SERIES-DESIGN.md. EditorGeometry und Editor übernehmen die Inhaltsfläche mit AffineTransform, nativen Resize-Griff, festes Seitenverhältnis, 75–200 %, Größen-Recall und Bildschirm-Fitting.

Stromvoice-Grundfläche 660 × 790, um drei gleich große Klangregler, Spektrum, Pegel und Kalibrierung ohne zu kleine Beschriftungen unterzubringen. Der Stromclip-Header einschließlich Statusfeld ist geometrisch identisch. Nur Produkttitel, Mikrofon und Untertitel sind angepasst. Das Original-Logo bleibt unverändert. Beschriftungen 13–18 px, Titel 38 px, Reglerwerte 18 px.

Input und Output sind kompakte editierbare Zahlenfelder. Der Goldverlauf zeigt die echte statische Filterübertragung einschließlich Low Cut; die dynamischen Reduktionen haben eigene dB-Anzeigen. Das Eingangs-Bandspektrum hat eine getrennte dBFS-Skala. Keine dekorativen Analysewerte.

Die Grundgröße ist auf 100 % gut lesbar, der Griff skaliert alle Inhalte proportional. Auf Bildschirmen unter der Mindestfläche von 495 × 593 plus Fensterrahmen können Betriebssystem/Host zusätzliche Einschränkungen verursachen. Die Mindestgröße wird nicht zugunsten unlesbarer Schrift unterschritten.
