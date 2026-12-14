# Stromvoice v0.2 DEV

Musikalische Sprachbearbeitung für Live-Einsatz und Sprachproduktion: CLEAN, ENHANCE und DYNAMICS, 25 Sekunden LEARN VOICE, vollständiger Bypass und **0 Samples zusätzliche Transportlatenz**. Windows x64 VST3, Mono/Stereo, float32/float64. Hersteller: Stromschlag Audio.

0.2 überarbeitet die in der praktischen Abnahme beanstandete geringe Wirkung von 0.1: kräftigerer stimmabhängiger Shelf-/Bell-EQ, zweistufige Sprachkompression mit passenden kalibrierten Detektorschwellen, überprüfter Expander/De-Esser und vollständige FFT-Anzeige. Der Low Cut ist jetzt verbindlich ein kausaler Butterworth-Hochpass vierter Ordnung: 90 Hz ab Werk, kalibriert 85–100 Hz, 24 dB/Oktave. Er bleibt bei ENHANCE 0 % aktiv.

Dies ist eine **Entwicklungsversion zur klanglichen Abnahme**, kein offizielles Release. Automatische Wirksamkeitsmessungen und rechtmäßig nutzbare A/B-Dateien liegen bei; eine subjektive Verbesserung wird damit nicht als abgenommen behauptet. Die abschließende Beurteilung anhand eigener Hörspielstimmen und Live-Mikrofone erfolgt durch den Auftraggeber. Nach Auslieferung von 0.2 DEV erfolgt keine Weiterentwicklung bis zur nächsten praktischen Abnahme.

## Downloads

- [Windows x64 VST3](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/dev/0.2/downloads/Stromvoice-0.2-DEV-Windows-x64-VST3.zip)
- [Vollständiger Quellcode mit JUCE 8.0.9](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/dev/0.2/downloads/Stromvoice-0.2-DEV-Source.zip)
- [A/B-Stimmen 6930 und 1320](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/dev/0.2/downloads/Stromvoice-0.2-DEV-AB-6930-1320.zip)
- [A/B-Stimmen 260 und 5639](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/dev/0.2/downloads/Stromvoice-0.2-DEV-AB-260-5639.zip)
- [SHA256](downloads/SHA256SUMS-0.2-DEV.txt) · [Testprotokoll](docs/TESTPROTOKOLL.md) · [Buildnachweis](docs/BUILDINFO.json)
- [Installation und Bedienung](docs/INSTALLATION.md) · [DSP und Zustandsformat](docs/TECHNIK.md) · [Windows-GUI](docs/Stromvoice-0.2-DEV-100.png)

## Build

CMake ≥3.22 und C++17-Compiler; Windows: Visual Studio 2022 x64. `cmake -S . -B build -A x64`, `cmake --build build --config Release`, `ctest --test-dir build -C Release --output-on-failure`. Quellpaket enthält JUCE vollständig. Im Git-Checkout lädt CMake den mit SHA256 fixierten JUCE-Commit, sofern `third_party/JUCE` fehlt. Linux benötigt die in `.github/workflows/dev.yml` genannten Entwicklungsbibliotheken und für GUI-Tests einen X-Server/Xvfb. `-DAUDIO_DSP_ONLY=ON` baut die portablen DSP-Prüfungen ohne GUI. `-DSTROMVOICE_SANITIZE=ON` aktiviert ASan/UBSan bei GCC/Clang.

Keine zusätzlichen Klangregler, kein Lookahead, kein Linear-Phase-EQ, keine permanente Lautheitsnormalisierung. Plugin-/Parameter-IDs bleiben gegenüber 0.1 erhalten; alte Kalibrierungen verlangen neues LEARN. Keine Änderungen an Stromclip, anderen LIVE SERIES-Produkten, Homepage oder bestehendem Bundle.

AGPL-3.0; Lizenzen und Herkunft in [THIRD_PARTY.md](THIRD_PARTY.md).
