# Stromvoice v0.3 DEV

[De-Reverb R1: isolierter Forschungsstand mit Bericht und Hörvergleichen](research/dereverb/README.md). Noch keine Plugin-Integration.

Entwicklungsversion zur Hörabnahme auf Grundlage von dev/0.2. Korrigiert die praktische Rückmeldung zu Gain-Bedienung, Pausenabsenkung, Zischlautkontrolle und Lautheitsausgleich der Sprachkompression. Unveränderte Plugin-IDs und sechs Parameter-IDs, Mono/Stereo, float32/float64, **0 Samples zusätzliche und gemeldete Transportlatenz**.

- INPUT/OUTPUT: echte ±0,5-dB-Tasten, Haltewiederholung und direkte Zahleneingabe mit 0,01-dB-Parameterpräzision. Keine Ziehbedienung für Gain.
- CLEAN: bis 30 dB in etablierten Pausen, mit eigener Sprachaktivitäts-/Schutzzeit für leise Ausklänge und schnelle Wortanfänge. Keine Rauschunterdrückung gleichzeitig mit Sprache.
- De-Esser: tatsächlicher Detektor und Lernschwelle nach dem ENHANCE-EQ abgestimmt; selektiver Eingriff und gemessene Reduktionsanzeige.
- DYNAMICS: vier aus LEARN berechnete, begrenzte Kompensationsstützstellen; Qualifizierung auf Sprachaktivität verhindert den Zuschlag in etablierten Pausen. Keine laufende Lautheitsnormalisierung.

Low Cut unverändert: 90 Hz ab Werk, LEARN 85–100 Hz, 24 dB/Oktave, kausaler Minimum-Phase-Butterworth vierter Ordnung über zwei Biquads. Auch bei ENHANCE 0 aktiv, global vollständig umgangen, tatsächliche Kurve in Gold. Fußzeile verbindlich `v0.3 DEV`.

## Downloads

- [Windows x64 VST3](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/dev/0.3/downloads/Stromvoice-0.3-DEV-Windows-x64-VST3.zip)
- [Vollständiger Quellcode mit JUCE 8.0.9](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/dev/0.3/downloads/Stromvoice-0.3-DEV-Source.zip)
- Hörpakete mit allen fünf Makrostufen: [6930](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/dev/0.3/downloads/Stromvoice-0.3-DEV-AB-6930.zip), [1320](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/dev/0.3/downloads/Stromvoice-0.3-DEV-AB-1320.zip), [260](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/dev/0.3/downloads/Stromvoice-0.3-DEV-AB-260.zip), [5639](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/dev/0.3/downloads/Stromvoice-0.3-DEV-AB-5639.zip)
- [SHA256](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/dev/0.3/downloads/SHA256SUMS-0.3-DEV.txt) · [Testprotokoll](docs/TESTPROTOKOLL.md) · [Wirksamkeitsmessungen](docs/WIRKSAMKEIT.md) · [Buildnachweis](docs/BUILDINFO.json)
- [Bedienung](docs/INSTALLATION.md) · [Technik](docs/TECHNIK.md) · [Windows-GUI](docs/Stromvoice-0.3-DEV-100.png)

Nach einem Update aus 0.1/0.2 ist neues **LEARN VOICE** nötig; Reglerwerte und Fenstergröße bleiben erhalten. Bitte die gleichen Bedingungen wie im Einsatz verwenden und natürlich mit leisen/lauten Stellen und Pausen sprechen. Der gelernte Ausgleich ist eine feste Charakteristik. Eine spätere, stark veränderte Performance kann weiterhin vom Lernpegel abweichen. Ausgangsspitzen sind ohne Lookahead nicht absolut begrenzt: Sprachlautheit und Spitzen werden getrennt berichtet.

## Build

CMake ≥ 3.22, C++17; Windows: Visual Studio 2022 x64. `cmake -S . -B build -A x64`, `cmake --build build --config Release`, `ctest --test-dir build -C Release --output-on-failure`. JUCE vollständig im Quellpaket; Git-Checkout lädt bei Bedarf den mit SHA256 fixierten Commit. Python 3 wird für die nativen Maus-/Tastaturtests auf der Windows-Auslieferungsplattform benötigt, nicht zur Plugin-Laufzeit. Die OS-Eingabeprüfungen benötigen einen freien Prüfdesktop. `-DSTROMVOICE_NATIVE_MOUSE_TESTS=ON` aktiviert diese optional auch auf Linux; dort sind ein geeignetes X-Display und XTest erforderlich. Die regulären Linux-DSP-/Prozessor-/GUI-/VST3-Tests benötigen Xvfb. `-DAUDIO_DSP_ONLY=ON` benötigt kein JUCE/GUI; `-DSTROMVOICE_SANITIZE=ON` aktiviert ASan/UBSan bei GCC/Clang.

Keine offizielle Veröffentlichung und kein Tag. Keine Änderungen anderer LIVE SERIES-Plugins, des Stromclip-Releases, der Homepage oder eines bestehenden Bundles. Abschließende Hörabnahme in Studio One und mit eigenen Mikrofonen durch den Auftraggeber; anschließend praktische Rückmeldung abwarten. AGPL-3.0, siehe LICENSE und THIRD_PARTY.md.
