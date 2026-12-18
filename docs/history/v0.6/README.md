# Stromvoice v0.6 DEV

Technische Hörabnahmefassung: weniger Präsenz-/Air-Anhebung, breiterer und auch bei leisen HF-Anteilen wirksamerer De-Esser, optionale Kalibrierung mit früherem Abschluss bei stabilen Daten. **Kurzer/diffuser Raumhall bleibt ungelöst.** Neue Hallprototypen werden wegen unzureichender Sprachschonung nicht integriert; eine neutrale Stufe wird nicht als Erfolg ausgegeben.

## Download

- [Windows x64 VST3](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/dev/0.6/downloads/Stromvoice-0.6-DEV-Windows-x64-VST3.zip)
- [Vollständiges Quellpaket einschließlich JUCE](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/dev/0.6/downloads/Stromvoice-0.6-DEV-Source.zip)
- [SHA256](downloads/SHA256SUMS-0.6-DEV.txt)
- [Änderungen](docs/AENDERUNGEN-0.6.md) · [Testprotokoll](docs/TESTPROTOKOLL.md) · [Messungen und Grenzen](docs/WIRKSAMKEIT.md) · [Buildnachweis](docs/BUILDINFO.json)

**Name weiterhin Stromvoice, Bundle weiterhin Stromvoice.vst3.** Bisherigen kompletten Ordner sichern und gleichnamig unter `C:\Program Files\Common Files\VST3\Stromvoice.vst3` ersetzen. Keine umbenannte zweite Kopie installieren. IDs und Automation unverändert. Projektkopie behalten; neue Modell5-Zustände nicht in ältere Versionen zurückladen. [Installation/Bedienung](docs/INSTALLATION.md).

Werkseinstellungen bearbeiten sofort. LEARN ist optional, maximal25 s und bei wiederholt ausreichenden stabilen normalen Sprachdaten früher. Keine besonderen Lautübungen nötig. Alte Kalibrierungen werden konservativ überführt, DYNAMICS-/Makeup-/CLEAN-/Low-Cut-/EQ-/Echofelder bleiben erhalten. DYNAMICS-Code und schnellere CLEAN-Zeitsteuerung aus v0.5 unverändert. Hoher CLEAN kann Atemausklänge mit absenken; statischer Lautheitsausgleich ist begrenzt, kein Limiter.

Signalweg und Reglerfolge DE-REVERB · CLEAN · ENHANCE · DYNAMICS. INACTIVE: NO MODEL bedeutet kein Raum-Eingriff, auch bei100 %, nicht „kein Hall vorhanden“. Die vorhandene enge Einzelecho-Korrektur ist keine allgemeine Halllösung. Weiteres Anlernen allein behebt ungeeigneten Kurzraumhall nicht.

Tatsächliche und gemeldete zusätzliche Transportlatenz **0 Samples**, Mono/Stereo, float32/64; vollständiger Signalverlauf und native VST3 geprüft. Kein Lookahead/verzögerter Wet-Zweig. Low Cut90 Hz ab Werk, gelernt85–100 Hz, kausaler Minimum-Phase-Butterworth vierter Ordnung/24 dB/Oktave, auch bei ENHANCE0 aktiv. Globaler Bypass umgeht sämtliche Stufen und Gains. Output-Headroom prüfen: Float-Peaks können über0 dBFS liegen.

Persönliche Aufnahme, Transkription, Profile und abgeleitete Vorher-/Nachher-Dateien bleiben ausschließlich lokal im privaten Arbeitsbereich und sind nicht Bestandteil öffentlicher Pakete. Öffentliche Messungen verwenden die dokumentierten CC-BY-Sprachquellen. **Direktes Abhören war in dieser Sitzung nicht möglich; keine klangliche Freigabe behauptet.** Technische Messung und praktische Hörabnahme sind getrennt.

Windows8/8, Linux5/5, ASan/UBSan3/3 und pluginval Strictness8 bestanden. Native Maus-/Tastaturprüfung einschließlich tatsächlicher Skalierungsgrenze dokumentiert. LIVE SERIES mit v0.6 DEV, originalen Assets und Gain-Klickbedienung erhalten. [Windows-GUI](docs/Stromvoice-0.6-DEV-100.png).

## Build

CMake≥3.22, C++17, unter Windows Visual Studio2022 x64:

```
cmake -S . -B build -A x64
cmake --build build --config Release --parallel 3
ctest --test-dir build -C Release --output-on-failure
```

JUCE vollständig im Quellpaket; Git-Checkout lädt bei Bedarf den SHA256-fixierten Commit. Python3 für Windows-Maustests, nicht zur Plugin-Laufzeit. `-DAUDIO_DSP_ONLY=ON` baut portable Tests und Vergleichsrenderer. `-DSTROMVOICE_SANITIZE=ON` aktiviert ASan/UBSan. Offline-Methodik in [research/feedback-0.6](research/feedback-0.6/README.md).

**Kein offizielles Release/Tag.** Bisherige Downloads und veröffentlichtes Stromclip unverändert. Entwicklungsstopp nach Auslieferung bis zur praktischen Rückmeldung. AGPL-3.0, siehe LICENSE/THIRD_PARTY.md.
