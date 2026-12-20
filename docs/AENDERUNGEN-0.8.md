# Stromvoice v0.8 DEV · Änderungen

Ausgangsstand: `dev/0.7`, `579197aebcb35c30b1ccd88b7fe58d298c05c3b5`. Bei Arbeitsbeginn kein neuerer maßgeblicher Entwicklungsstand. Plugin heißt weiterhin **Stromvoice**, Bundle **Stromvoice.vst3**. Kein neuer Plugin-Eintrag, keine neuen Parameter.

- ENHANCE verwendet jetzt die vollständige Natural-Stufe aus dem eigenen Doppelgänger v2.7: begrenztes Hochfrequenzband gegen tieferes Stimmreferenzband, Bandanteil am Gesamtsignal, schnelle Gain-Hüllkurve und dynamisches Höhen-Shelf. Die bisherige Stufe einschließlich zusätzlicher dynamischer Präsenzabsenkung ist entfernt. Keine neue statische Aufhellung als Gegenmaßnahme. Das vorhandene Klang-EQ bleibt unverändert.
- Neue Makrozuordnung: ENHANCE 25/50/75/100 % entspricht Natural-Stärke 0,2/0,4/0,6/0,8. Maximale Shelf-Tiefen 2,8/5,6/8,4/11,2 dB sind Obergrenzen, keine garantierte Vollsignalabsenkung.
- DE-REVERB behält seine bewährte Hüllkurve und Schutzfunktionen. Neue 50 % entsprechen bisherigen 75 %, am oberen Ende 12 % mehr Reduktionstiefe in dB. Das ist eine technische Kennlinie, keine Prozentangabe wahrgenommener Trockenheit. 0 % neutral; kein LEARN nötig.
- CLEAN und DYNAMICS bleiben klanglich unverändert. Kurze Stöße können CLEAN weiterhin öffnen. Keine langsamere Sprachöffnung eingeführt, weil eine sichere Unterscheidung vom Sprachansatz ohne zukünftige Information nicht nachgewiesen ist.
- Schema5 bleibt erhalten; neues Kalibriermodell7. Ein gespeicherter alter De-Esser-Bandmittelpunkt wird in eine untere Natural-Bandgrenze überführt. Alle übrigen Profildaten und die sieben Parameter bleiben erhalten. Optionaler Lernhinweis sperrt keine Bearbeitung. Alte Schwellen-/Ratio-Felder werden für Zustandskompatibilität mitgeführt, steuern den neuen De-Esser aber nicht mehr.

Name, IDs, Automationszuordnungen, Reglerfolge, Standardwerte, Fenstergröße/Skalierung und globale Umgehung bleiben erhalten. Fußzeile: `LIVE SERIES · v0.8 DEV · VST3`. Alte Projekte mit DE-REVERB >0 oder ENHANCE >0 können bewusst anders klingen. Für einen unveränderten Klang v0.7-Projektkopie und altes Bundle aufbewahren. Alte DEV-Pakete werden nicht überschrieben; keine Homepage-/Bundle-/Stromclip-Änderungen und kein offizielles Release/Tag.

Dies ist eine technisch geprüfte Fassung zur praktischen Hörabnahme. Keine menschliche Hörabnahme, Studio-One-Abnahme oder garantierte Hallentfernung behauptet. Nach Auslieferung praktische Rückmeldung abwarten.
