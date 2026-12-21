# Stromvoice v1.2 · tatsächliches Release-Testprotokoll

Getesteter Produkt-Commit: `80c52f1a0c47b37ea1bd93a475e673850cccefef`. Abgenommene Grundlage: `v1.0` / `361c78e22f4a8a451bdb401244e9dd5d25876124`.

[Abgeschlossener nativer Validierungslauf](https://github.com/StromschlagProductions/Stromvoice-vst/actions/runs/50918478394). Windows-, Linux- und Sanitizer-Jobs sind vollständig erfolgreich. Paket-/Screenshot-Erstellung und Veröffentlichung verwenden exakt diesen Produkt-Commit.

| Prüfung | Tatsächliches Ergebnis |
|---|---|
| Windows x64 | Nativer Release-Build, alle bestehenden CTest-Prüfungen bestanden |
| Linux | Nativer Build und alle bestehenden Prozessor-/Zustands-/GUI-Prüfungen bestanden |
| pluginval | Strictness 8 unter Windows und Linux, vollständig abgeschlossenes SUCCESS ohne Fehlermarker |
| ASan/UBSan | Vorhandene instrumentierte Prüfungen bestanden; Umfang siehe vollständige Logs |
| Audio/Kompatibilität | Klangformung, De-Essing, DE-REVERB und Gains (CLEAN/DYNAMICS 0, unterhalb des Spitzenschutzes) samplegleich zu eingefrorenem v1.0; neue DYNAMICS-Kennlinie steigt durchgehend, Ausgang bleibt unter −1 dBFS Samplespitze, CLEAN blendet später und weicher aus bei gleicher Pausentiefe, gespeicherte Werte gelten ab dem ersten Sample; IDs, Schema6 und alte Zustände geprüft |
| GUI | v1.2 mit Broadcast-Schalter, sieben echte Windows-Aufnahmen (75–200 %, 2× Pixeldichte und Broadcast AUS); vorhandene Skalierungs-, Recall- und Bypass-Prüfungen bestanden |
| Pakete | CRC, SHA256, AMD64-PE, VST3-Name/Version/CIDs, Binärhash, vollständiger passender Quellcode, JUCE und Lizenzen geprüft |

Rohprotokolle und tatsächliche Diagnosedaten liegen im vollständigen Source-Paket unter `docs/releases/v1.2/validation/`. Der genaue Stand und die eingefrorenen Quelldateihashes stehen in `docs/BUILDINFO.json`. Die Quellen im Source-Archiv wurden gegen sämtliche aufgezeichneten Release-Build-Eingaben geprüft. Die veröffentlichte DLL bleibt bytegleich mit dem validierten Windows-Build.

Die Änderungen an CLEAN, DYNAMICS und Ausgang wurden mit echten Sprachaufnahmen gemessen; eine menschliche Hörabnahme oder Studio-One-Prüfung von v1.2 wird nicht behauptet. Screenshots stammen aus dem tatsächlichen Editor mit den vorhandenen dokumentierten Testsignalen, nicht aus einer Studio-One-Sitzung. Der Spitzenschutz begrenzt Samplespitzen ohne Lookahead und ist kein True-Peak-Limiter. Einzelheiten und Grenzen in docs/TECHNIK.md und docs/BROADCAST.md. Produktgrenzen und notwendige Upgrade-/RELEARN-Schritte bleiben gemäß Installation, Technik und Migration bestehen.
