# v0.8 · nachvollziehbare Messung

`natural-results.json`: vier reale LibriTTS-Stimmen, zwei Eingangspegel, Werkseinstellungen ohne LEARN. Automatische20-ms-Kandidaten aus dem unveränderten Low-Cut-Signal: HF4500–11500 Hz relativ120–3000 Hz>−12 dB und HF/Gesamt>0,08; Aktivität>−30 dB relativ Spitzen-Frameenergie. Stimmhafte Kontrollframes: Relation<−18 dB und mindestens drei Frames Abstand zu Kandidaten. Das sind keine bestätigten Phoneme. Isolierte Zusatzabsenkung gegen EQ-only, ohne Abgleich der Rohdaten. Leise Frames sind energetische Proxys, keine semantisch bestätigten Wortenden. Quellstimmen/Attribution wie `../feedback-0.5/sources/libritts`.

`sustain-results.json`: vier bekannte trockene LibriSpeech-Stimmen mit fünf deterministischen Raumvarianten plus zusätzliche Ausklangformen/Pegel/Ereignisabstände und physische Raumdateien. Keine neue Envelope-Konstanten-Anpassung an diese Prüfsignale. Der neue Reglerweg ist eine beauftragte Neuzuordnung, kein behaupteter unabhängiger Training/Test-Nachweis für Sprachqualität.

Reproduktion: `tools/natural_deesser_qa.py OLD_RENDER NEW_RENDER LIBRITTS_SELECTED_ROOT OUTPUT [PRIVATE_WAV]`, `tools/sustain_qa.py OLD_RENDER NEW_RENDER CORPUS OUTPUT - REAL_ROOM_DIR`. Alle Offline-Abhängigkeiten in `tools/requirements-qa.txt`. Ausgabe privat halten. `tools/natural_control_qa.cpp` und `feedback_cpu.cpp` mit C++17 und `-I Source` separat kompilieren. Die unveränderte vorherige Engine aus Git-Commit579197a verwenden; CLI `tools/render.cpp` für beide bauen. Neue Fabrikbandgrenze5500, alte6000 Hz; keine Trainingsschwellen übertragen.

Referenz: Originalcode Doppelgänger v2.7 bei82f1ff6, optionaler CMake-Test `DeesserReference`. Nicht nur eine nachgebaute Sollformel getestet. Kein Referenz-Autogain, keine zusätzlichen Stufen. Die persönliche Aufnahme und alle dazugehörigen Metriken/Medien sind hier ausdrücklich nicht enthalten.

Messung ist keine Hörabnahme. Hohe Sustain-Werte verkürzen auch natürliche Ausklänge; markante kurze Reflexionen innerhalb von Wörtern bleiben eine Grenze. Der neue De-Esser kann ebenfalls erwünschte HF während eines Ereignisses reduzieren. Siehe `docs/WIRKSAMKEIT.md`.
