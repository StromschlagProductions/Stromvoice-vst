# Stromvoice v0.5 DEV installieren und prüfen

1. DAW schließen. Bisherigen kompletten `Stromvoice.vst3`-Ordner und Projekte sichern.
2. Windows-x64-ZIP entpacken. Den vollständigen gleichnamigen Bundle-Ordner nach `C:\Program Files\Common Files\VST3\Stromvoice.vst3` kopieren und den bisherigen ersetzen.
3. VST3 neu scannen. Das Plugin heißt weiterhin **Stromvoice** von **Stromschlag Audio**, mit denselben Plugin-/Parameter-IDs. Keine zweite umbenannte Kopie installieren.
4. Zunächst eine Projektkopie öffnen; GUI-Fußzeile auf **v0.5 DEV** prüfen. Neue Zustände können nicht in ältere Stromvoice-Versionen zurückgeladen werden.

Keine zusätzliche Software oder Netzverbindung zur Plugin-Laufzeit. ZIP-Prüfsummen in SHA256SUMS-0.5-DEV.txt; PowerShell: `Get-FileHash .\Stromvoice-0.5-DEV-Windows-x64-VST3.zip -Algorithm SHA256`.

## Bedienung

Reglerreihenfolge **DE-REVERB · CLEAN · ENHANCE · DYNAMICS** entspricht dem Hauptsignalweg. Input/Output±0,5 dB pro Klick, bei Gedrückthalten Wiederholung. Zahlenfeld für direkte Eingabe; Punkt/Komma,−24…+24 dB. Fenster am Griff proportional75–200 % skalieren; verfügbare Bildschirmfläche begrenzt die tatsächliche Größe.

- **CLEAN:** Hintergrund in etablierten Pausen, jetzt schneller. Mit25–50 % beginnen; bei100 % leise Anschlüsse/Atem besonders prüfen. Keine Rauschtrennung während Sprache.
- **ENHANCE:** stimmabhängiger Klang-EQ mit stärker selektivem De-Esser. Mit0/25/50/75/100 % vergleichen. Aufhellung und Zischlautreduktion sind verschiedene Wirkungen desselben Makros; die Abstimmung bleibt Teil der Hörabnahme.
- **DYNAMICS:** bisherige Kompression und begrenzter gelernter Lautheitsausgleich erhalten. Keine laufende Normalisierung; nach LEARN unveränderte Stützstellen. Pausen erhalten keinen Makeup-Zuschlag.
- **DE-REVERB:** Standard0 %. Für einen Versuch25 s **LEARN VOICE** mit natürlicher Sprache/Pausen im tatsächlich verwendeten Raum ausführen. ECHO LEARNED erlaubt einen Vergleich0/25/50/75/100 %. NO RELIABLE ECHO bedeutet: keine passende stabile Einzelreflexion erkannt, Stufe bleibt neutral. Dies ist bei kurzem/diffusem Raumhall zu erwarten und kein Defekt des Reglers. LEARN REQUIRED verlangt zunächst eine neue Kalibrierung. Ändert sich die Mikrofon-/Raumposition: neu lernen oder0 %. Ein altes Modell kann Klang färben oder Echos hinzufügen.

LEARN verlangt Audio vom Host; bei Live-Eingang Monitoring aktivieren. CANCEL behält das bisherige Profil. RESET setzt nur Kalibrierung zurück. RELEARN DE-ESS bei alten0.3/0.4-Zuständen betrifft die geänderte De-Esser-Kalibrierung; bisherige DYNAMICS-Kalibrierung bleibt zunächst erhalten. RELEARN VOICE bei0.1/0.2 verlangt wie bisher neues Lernen. Fehlversuche ersetzen keine gültige Kalibrierung. Analysehinweise bei Überlastung, zu wenig Sprache/Pausen, Clipping oder während LEARN verändertem Input Gain beachten.

Goldene Kurve: tatsächlich verwendeter EQ/Low Cut. Graublau: gemessenes Eingangsspektrum. EXP/COMP/DE-ESS: tatsächlich angewendete Reduktionen mit kurzer Spitzenhaltezeit; DE-ESS ist Vollband-Energiereduktion, nicht bloß interner HF-Sollwert. Input/Output: Sample-Peaks. Globaler BYPASS umgeht sämtliche Stufen und beide Gains. Low Cut bleibt sonst auch bei ENHANCE0 aktiv:90 Hz ab Werk, gelernt85–100 Hz,24 dB/Oktave.

## Hörabnahme und Grenzen

Die beigefügten Hörpakete trennen EQ, De-Esser, CLEAN, DYNAMICS und Hallstufe und enthalten0/25/50/75/100 %, v0.4-Vergleiche, trockene Referenzen, ungeeignete Fälle und entfernte Signalanteile. MATCHED-Dateien sind offline lautheitsangepasst; Plugin und Messungen verwenden keine versteckte Normalisierung. REMOVED/RAW zunächst leise abhören; diese Differenzen sind unnormalisiert, aber mit dem gemeinsamen Headroom der jeweiligen Vergleichsgruppe gespeichert.

Stabile31-/65-ms-Einzelechos konnten messbar reduziert werden. Kurze7-ms-/mehrfache frühe Reflexionen, diffuser Hall und lange Raumfahnen bleiben ungelöst. Die konkrete Problemaufnahme des Auftraggebers fehlt; deren Fall ist damit ausdrücklich nicht als gelöst bewertet. Lokale Sprachschäden, Lispeln, Pumpen und subjektive Natürlichkeit müssen mit den eigenen Aufnahmen abschließend gehört werden. Bereits gemessene Grenzen stehen in WIRKSAMKEIT.md.

Kein Lookahead-Limiter/Hard Clipper, keine absolute Peak- oder Rückkopplungsgarantie.0 Samples bezeichnet tatsächliche zusätzliche Plugin-Transportlatenz; Interface-/Treiber-/Hostlatenz und normale Filterphase bleiben bestehen. Die manuelle Studio-One-/Live-/Hörabnahme ist offen. DEV zur Hörabnahme, kein offizielles Release. Anschließend Entwicklungsstopp bis zur Rückmeldung.
