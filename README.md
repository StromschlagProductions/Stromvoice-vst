# Stromvoice 1.1

**Stromschlag Audio · LIVE SERIES · v1.1**

Sprachbearbeitung für Aufnahme und Live-Moderation mit **0 Samples tatsächlicher und gemeldeter Zusatzlatenz**. Der neue Schalter **BROADCAST** ergänzt adaptive Klangformung, langsamen begrenzten Phrasenausgleich und abgestimmte Körper-/Spitzenkompression. Ohne vorheriges LEARN verwendbar.

**BROADCAST aus ist die bisherige v1.0-Verarbeitung.** Neue Instanzen und alte Projekte starten damit ausgeschaltet. Die vier Hauptregler DE-REVERB · CLEAN · ENHANCE · DYNAMICS und ihre bisherigen IDs/Automationen bleiben erhalten. Nur der neue Schalter wird angehängt. Plugin heißt weiterhin Stromvoice, Bundle Stromvoice.vst3.

![Stromvoice v1.1 – tatsächlicher Windows-Editor mit Broadcast](https://github.com/StromschlagProductions/Stromvoice-vst/releases/download/v1.1/Stromvoice-v1.1-100.png)

- [Stromvoice 1.1 · offizielles Release](https://github.com/StromschlagProductions/Stromvoice-vst/releases/tag/v1.1)
- [Windows x64 VST3](https://github.com/StromschlagProductions/Stromvoice-vst/releases/download/v1.1/Stromvoice-v1.1-Windows-x64-VST3.zip)
- [Vollständiger Quellcode mit JUCE und Lizenzen](https://github.com/StromschlagProductions/Stromvoice-vst/releases/download/v1.1/Stromvoice-v1.1-Source.zip)
- [SHA-256](https://github.com/StromschlagProductions/Stromvoice-vst/releases/download/v1.1/SHA256SUMS.txt)
- [Tatsächliches Testprotokoll](https://github.com/StromschlagProductions/Stromvoice-vst/releases/download/v1.1/Stromvoice-v1.1-Testprotokoll.md) · [Native Buildinformationen](https://github.com/StromschlagProductions/Stromvoice-vst/releases/download/v1.1/Stromvoice-v1.1-BUILDINFO.json)

Das Windows-ZIP enthält ausschließlich den vollständigen Ordner **Stromvoice.vst3**. Lizenz-/Copyrighttexte und Source-Verweis liegen darin unter Contents/Resources/Licenses. Keine lose Zusatzdatei neben dem installierbaren Plugin. Das separate Source-ZIP enthält vollständige Quellen, JUCE, Ressourcen, Lizenzen und Prüfnachweise.

## Bedienung

BROADCAST einschalten und zunächst ENHANCE/DYNAMICS um40–50 % vergleichen. ENHANCE steuert die adaptive tonale Formung und den bewährten Natural-De-Esser. DYNAMICS dosiert Phrasenausgleich, Kompression und begrenztes Makeup gemeinsam. Hohe Werte sind eine Reserve. Pegelangeglichen vergleichen; lauter ist kein Nachweis besserer Qualität.

ENHANCE0 ist tonal neutral, DYNAMICS0 schaltet den neuen Pegelausgleich und die neue Kompression/Makeup aus. Low Cut, CLEAN, DE-REVERB und Input/Output bleiben unabhängig bedienbar; globaler BYPASS umgeht alles. BROADCAST benötigt kein zusätzliches Anlernen. Optionales normales LEARN liefert stimmbezogene Referenzen wie bisher.

[Installation](docs/INSTALLATION.md) · [Upgrade/Kompatibilität](docs/UPGRADE.md) · [Broadcast-Technik und Grenzen](docs/BROADCAST.md) · [Technik](docs/TECHNIK.md)

Keine Sättigung, Stereo-Verbreiterung oder neue Hallbearbeitung. Die kausale Spitzenkompression ist **kein garantierter True-Peak-Limiter**. Ausgangsreserve prüfen; Float-Peaks oberhalb0 dBFS sind möglich. Persönliche Aufnahmen und daraus abgeleitete Vergleiche bleiben privat. Für den neuen Modus wird keine menschliche Hörabnahme oder Studio-One-Prüfung behauptet.

## Build

CMake≥3.22, C++17; Windows Visual Studio2022 x64. Vollständiges Source-ZIP enthält JUCE8.0.9; Git-Checkout lädt bei Bedarf den gepinnten JUCE-Commit mit SHA256-Prüfung.

```
cmake -S . -B build -A x64
cmake --build build --config Release --parallel 3
ctest --test-dir build -C Release --output-on-failure
```

Optional: AUDIO_DSP_ONLY, STROMVOICE_SANITIZE und der unveränderte externe Doppelgänger-v2.7-Referenzvergleich. Native Windows/Linux, Sanitizer, GUI, OS-Maus-/Tastatur und Pluginval Strictness8 laufen vor der offiziellen Veröffentlichung. Die Release-Assets enthalten die tatsächlich abgeschlossenen Nachweise zum geprüften Commit. Kein öffentliches v1.0-Asset wird ersetzt. LIVE SERIES bleibt außerhalb des Hörspiel-Bundles. AGPL-3.0.
