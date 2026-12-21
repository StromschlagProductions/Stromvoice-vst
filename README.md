# STROMVOICE – Zero Latency Narrator Channel

VST3-Kanalzug für Sprache, für Aufnahme, Live-Moderation und Hörspiel. Er senkt Hintergrund und Raumhall ab, formt den Stimmklang, entschärft S-Laute und gleicht laute und leise Stellen aus. Dabei entsteht keine zusätzliche Verzögerung: Man kann sich beim Einsprechen direkt durch das Plugin hören.

**⬇ Download (Windows · VST3):** https://github.com/StromschlagProductions/Stromvoice-vst/releases/latest

![Stromvoice](https://github.com/StromschlagProductions/Stromvoice-vst/releases/download/v1.2/Stromvoice-v1.2-100.png)

## Was Stromvoice kann

- **0 Samples Latenz**, tatsächlich und gemeldet. Kein Vorausschauen, kein verzögerter Signalanteil.
- **LEARN VOICE** hört bis zu 25 Sekunden zu und stimmt die Regler auf Stimme und Grundrauschen ab. Es wird nichts aufgenommen oder gespeichert.
- **Vier Regler statt vieler Einzelgeräte**, jeder bei 0 % ganz aus.
- **Spitzenschutz am Ausgang:** hält die Samplespitzen unter −1 dBFS, ohne Verzögerung. Normale Pegel bleiben unberührt.
- **BROADCAST** für einen dichten, präsenten Sprecherklang mit langsamem Ausgleich lauter und leiser Sätze.
- Alle Regler automatisierbar, Fenstergröße 75–200 %, wird mit dem Projekt gespeichert.

## Regler

| Regler | Wirkung |
|---|---|
| **DE-REVERB** | Verkürzt den Nachhall des Raums. Hohe Werte verkürzen auch leise Ausklänge. |
| **CLEAN** | Senkt den Hintergrund in Sprechpausen ab, bis zu 30 dB, und blendet nach Wortenden weich aus. Am zuverlässigsten nach LEARN. |
| **ENHANCE** | Klangformung für Sprache und De-Esser in einem. |
| **DYNAMICS** | Kompression mit Pegelausgleich: Leises und Lautes rücken zusammen. |
| **BROADCAST** | Schaltet auf den Sprecherklang um. ENHANCE und DYNAMICS dosieren ihn. |
| **INPUT / OUTPUT** | Pegel vor und hinter der Bearbeitung, ±24 dB. |
| **BYPASS** | Umgeht alles, auch Low Cut und Spitzenschutz. |

Neben dem Ausgangspegel steht **LIMIT**, sobald der Spitzenschutz eingreift.

## So geht es am schnellsten

1. Plugin auf die Sprecherspur legen.
2. **LEARN VOICE** drücken und normal sprechen, mit kurzen Pausen, bis CALIBRATED erscheint.
3. Mit den Vorgabewerten anfangen und nach Gehör nachregeln.

## Hinweise

- Ohne LEARN wirkt CLEAN nur bei sehr leisem Grundrauschen.
- Der Spitzenschutz begrenzt Samplespitzen. Zwischen den Samples können Spitzen minimal darüber liegen, er ersetzt also keinen True-Peak-Limiter im Mastering.
- Flüstern und stark verrauschte Sprache erhalten im Modus BROADCAST weniger Pegelausgleich.

## Installation (Windows)

1. Über den Download-Link oben das ZIP `Stromvoice-…-Windows-x64-VST3.zip` laden.
2. ZIP entpacken und den **ganzen Ordner** `Stromvoice.vst3` nach `C:\Program Files\Common Files\VST3` kopieren.
3. DAW neu starten bzw. Plugins neu scannen.

Mehr dazu: [Installation](https://github.com/StromschlagProductions/Stromvoice-vst/blob/v1.2/docs/INSTALLATION.md) · [Upgrade](https://github.com/StromschlagProductions/Stromvoice-vst/blob/v1.2/docs/UPGRADE.md) · [Technik](https://github.com/StromschlagProductions/Stromvoice-vst/blob/v1.2/docs/TECHNIK.md) · [Broadcast](https://github.com/StromschlagProductions/Stromvoice-vst/blob/v1.2/docs/BROADCAST.md)

## Versionen

- **1.2** – DYNAMICS: laute Stellen bleiben lauter als normale. CLEAN blendet Wortenden weicher aus. Neuer Spitzenschutz am Ausgang. BROADCAST braucht bei Stille nicht mehr Rechenleistung als sonst. Gespeicherte Einstellungen gelten ab dem ersten Ton. Hilfetexte überarbeitet, LEARN wird empfohlen. [Release-Hinweise](https://github.com/StromschlagProductions/Stromvoice-vst/releases/tag/v1.2).
- **1.1** – Neuer Modus BROADCAST. [Release-Hinweise](https://github.com/StromschlagProductions/Stromvoice-vst/releases/tag/v1.1).
- **1.0** – Erste offizielle Version. [Release-Hinweise](https://github.com/StromschlagProductions/Stromvoice-vst/releases/tag/v1.0).

## Qualität und Prüfung

Wenige Regler heißen nicht, dass wenig dahintersteckt. Vor jeder Veröffentlichung laufen automatisch:

- **pluginval, Stufe 8**, unter Windows und Linux: laden, Abtastraten und Puffergrößen wechseln, Einstellungen speichern und laden, alle Regler mit Zufallswerten.
- **Tests der Klangberechnung**, zusätzlich mit Speicher- und Fehlerprüfern: Latenz, Kennlinien, Spitzenschutz, Projekte aus älteren Versionen.
- **Echtzeitsicher:** Während der Wiedergabe wird kein Speicher angefordert und nirgends gewartet.

Testprotokoll, Prüfsummen und der vollständige Quellcode liegen bei jedem Release.

Quellcode bauen: CMake ab 3.22, C++17, unter Windows Visual Studio 2022. `cmake -S . -B build -A x64`, dann `cmake --build build --config Release`. Der aktuelle Quellcode liegt im Tag [v1.2](https://github.com/StromschlagProductions/Stromvoice-vst/tree/v1.2), dieser Branch enthält ältere Entwicklungsstände. Gebaut mit [JUCE](https://juce.com) 8, Lizenz AGPL-3.0. Stromvoice gehört zur LIVE SERIES und ist nicht Teil des Hörspiel-Bundles.

*Stromvoice soll das Arbeiten an der eigenen Stimme nicht ersetzen und auch nicht das Lernen, wie Kompressor, EQ und De-Esser zusammenspielen. Ich bin dankbar, dass ich diesen Weg selbst gegangen bin. Das Plugin soll nur die technische Umsetzung im Alltag einfacher machen.*

– Lars Eickstädt, Stromschlag Audio
