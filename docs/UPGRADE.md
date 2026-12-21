# Stromvoice 1.2 · Upgrade

DAW schließen, Projekt und bisherigen vollständigen Ordner Stromvoice.vst3 sichern, neuen gleichnamigen Ordner kopieren, neu scannen. Hersteller, Produktname, VST3-CIDs und alle acht Parameter mit IDs, Reihenfolge, Wertebereichen und Automation bleiben erhalten. Keine umbenannte Zweitinstallation.

**Vorhandene Projekte klingen etwas anders als mit 1.0/1.1:**

- Laute Stellen kommen mit DYNAMICS nicht mehr leiser heraus als normale.
- CLEAN blendet nach Wortenden später und weicher aus. Pausen werden gleich weit abgesenkt.
- Der Ausgang bleibt immer unter −1 dBFS Samplespitze. Unter −4 dBFS wird nichts verändert.

Gelernte Einstellungen bleiben erhalten. Der gelernte Pegelausgleich wird beim Laden einmal auf die neue DYNAMICS-Kennlinie umgerechnet; in den Messungen blieb die Lautheit dabei innerhalb von etwa 1 dB. Für die genaueste Abstimmung LEARN einmal neu ausführen, nötig ist es nicht.

Zurück zu 1.1: Stromvoice 1.1 liest auch mit 1.2 gespeicherte Projekte. Das gesicherte ursprüngliche Projekt bleibt der sicherste Weg. Zustände aus 1.0 und den Entwicklungsversionen werden wie bisher geladen, BROADCAST bleibt dabei aus.
