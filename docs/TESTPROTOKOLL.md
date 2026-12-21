# Stromvoice v1.1 · tatsächliches Release-Testprotokoll

Getesteter Produkt-Commit: `b8d32cd48d59858e735117d84917f64c980d5819`. Abgenommene Grundlage: `v1.0` / `361c78e22f4a8a451bdb401244e9dd5d25876124`.

[Abgeschlossener nativer Validierungslauf](https://github.com/StromschlagProductions/Stromvoice-vst/actions/runs/50833485042). Windows-, Linux- und Sanitizer-Jobs sind vollständig erfolgreich. Paket-/Screenshot-Erstellung und Veröffentlichung verwenden exakt diesen Produkt-Commit.

| Prüfung | Tatsächliches Ergebnis |
|---|---|
| Windows x64 | Nativer Release-Build, alle bestehenden CTest-Prüfungen bestanden |
| Linux | Nativer Build und alle bestehenden Prozessor-/Zustands-/GUI-Prüfungen bestanden |
| pluginval | Strictness 8 unter Windows und Linux, vollständig abgeschlossenes SUCCESS ohne Fehlermarker |
| ASan/UBSan | Vorhandene instrumentierte Prüfungen bestanden; Umfang siehe vollständige Logs |
| Audio/Kompatibilität | Broadcast AUS samplegleich zu eingefrorenem v1.0; bestehende IDs erhalten, neuer Parameter angehängt, Schema6 lädt alte Zustände mit Broadcast AUS; neue Broadcast-/Latenzprüfungen einschließlich vollständigem Wet-Pfad bestanden |
| GUI | v1.1 mit Broadcast-Schalter, sieben echte Windows-Aufnahmen (75–200 %, 2× Pixeldichte und Broadcast AUS); vorhandene Skalierungs-, Recall- und Bypass-Prüfungen bestanden |
| Pakete | CRC, SHA256, AMD64-PE, VST3-Name/Version/CIDs, Binärhash, vollständiger passender Quellcode, JUCE und Lizenzen geprüft |

Rohprotokolle und tatsächliche Diagnosedaten liegen im vollständigen Source-Paket unter `docs/releases/v1.1/validation/`. Der genaue Stand und die eingefrorenen Quelldateihashes stehen in `docs/BUILDINFO.json`. Die Quellen im Source-Archiv wurden gegen sämtliche aufgezeichneten Release-Build-Eingaben geprüft. Die veröffentlichte DLL bleibt bytegleich mit dem validierten Windows-Build.

Die frühere Grundfunktion von v1.0 wurde vom Auftraggeber akzeptiert. Für den neuen Broadcast-Modus werden Messungen und private pegelangeglichene Vergleiche bereitgestellt; keine menschliche Hörabnahme oder Studio-One-Prüfung wird behauptet. Screenshots stammen aus dem tatsächlichen Editor mit den vorhandenen dokumentierten Testsignalen, nicht aus einer Studio-One-Sitzung. Neue optionale adaptive Klangformung und begrenzte Phrasen-/Dynamikbearbeitung; kein Lookahead und kein True-Peak-Limiter. Einzelheiten und Grenzen in docs/BROADCAST.md und docs/WIRKSAMKEIT.md. Produktgrenzen und notwendige Upgrade-/RELEARN-Schritte bleiben gemäß Installation, Technik und Migration bestehen.
