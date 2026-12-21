# Stromvoice 1.1 · Messung und Grenzen

Messungen von v1.1. Die Änderungen von v1.2 an CLEAN, DYNAMICS und Ausgang stehen in [TECHNIK.md](TECHNIK.md).

BROADCAST AUS ist samplegleich zu v1.0. EIN ergänzt einen eigenen Sprach-EQ sowie begrenzten Phrasenausgleich und zwei Kompressionszeiten. Die Beurteilung beruht auf ausgeführten Messungen; keine menschliche Hörabnahme oder Studio-One-Prüfung.

Vier reale Stimmen mit bekannten künstlichen Phrasenpegeldifferenzen14 dB: Vergleich bei gleichem Eingangspegel ohne Abgleich der Rohdaten. CLEAN25, ENHANCE/DYNAMICS50 für v1.0/AUS, Broadcast mittel50/50 bzw. kräftig85/85. Die folgende Spanne ist der RMS-Unterschied zwischen den markierten6-s-Phrasen, kein vollständiger Natürlichkeitsindikator.

| Stimme | v1.0 / 1.1 AUS | Broadcast mittel | Broadcast kräftig |
|---|---:|---:|---:|
| 6930 | 3.51 dB | 7.51 dB | 6.68 dB |
| 1320 | 3.54 dB | 5.45 dB | 4.09 dB |
| 260 | 3.46 dB | 5.35 dB | 3.94 dB |
| 5639 | 8.48 dB | 8.31 dB | 6.29 dB |

Die neue Verarbeitung reduziert die angelegten Phrasenunterschiede deutlich, ist jedoch nicht in jedem Fall stärker nivellierend als die bereits kräftige v1.0-Kompression. Daraus wird keine pauschale Überlegenheit abgeleitet. Die neuen Zeitkonstanten lassen bewusst Betonungen zu. Beim stark HF-lastig gewählten kurzen Clip6930 fehlt geeignete anhaltende stimmhafte Aktivität: Phrasengain/Tone-Anpassung bleiben dort neutral, Kompression/De-Essing wirken dennoch. Das ist eine dokumentierte Grenze, kein Erfolg der Phrasenerkennung.

Auf den anderen Referenzstimmen arbeitet die Phrasennachführung mit tatsächlich angezeigten, begrenzten positiven und negativen Gains. Kräftige Körperkompression erreicht je Signal mehrere dB angewandte Reduktion; die zweite Stufe behandelt nur zusätzlich verbleibende kurze Spitzen. Bei einem definierten6-ms-Spitzenverlauf lag der Ausgangspeak gegenüber Körperkompression allein rund0,96 dB niedriger. Das ist kein Nachweis einer allgemeinen Peak-Garantie: der erste unerwartete Impuls bleibt kausal nicht vorhersagbar.

Synthetische Gegenprüfung: nach6 s gehaltener leiser stimmhafter Testphrase etwa3,58 dB tatsächlicher Lift. In der anschließenden etablierten Pause kein zusätzlicher Gain. Ein stationärer700-Hz-Fan-Proxy bei ungefähr−40 dBFS erhält ohne LEARN ebenfalls keinen stetigen Aufbau. Die Historie dient ausschließlich der Steuerung; das vollständige Ausgangssample wird aus dem aktuellen Eingang gebildet. Bei periodischen Störungen und stark unvoicierter/geraushafter Sprache bleibt diese Heuristik begrenzt.

Die EQ-Wirkung ist vom Signal und den verfügbaren stimmhaften Abschnitten abhängig. Keine feste Bass-/Höhenanhebung auf jede Aufnahme. Erhöhte Präsenz wird moderat geformt; Natural bleibt hinter dem tatsächlichen EQ. Spektrale Ereignis-/Kontrollfenster prüfen die lokale HF-Absenkung und Rückkehr, ersetzen keine S-/F-/Sch-Annotation oder Hörprüfung. Hohe Einstellungen können gewünschte HF während eines Ereignisses ebenfalls reduzieren.

LUFS und Spitzen sind getrennt ausgewertet. Mittel-/kräftige Einstellungen haben unterschiedliche rohe Ausgangslautheit. Die vorbereiteten Hörvergleiche verwenden deshalb jeweils einen festen Gain und gemeinsamen Headroom. Ein größerer Pegel allein gilt nicht als Qualitätsgewinn. Float-Peaks bleiben in Rohdaten erhalten; der Modus ist kein Limiter.

Persönliche Aufnahme zusätzlich ausschließlich lokal verarbeitet, keine persönlichen Medien/Metriken im öffentlichen Repository oder Release-Paket. Die abschließende klangliche Nutzerbeurteilung bleibt offen. Quellpfadprüfung, vollständige Wet-Gleichungen, unabhängige v1.0-Regression, Block-/Sampleratenmatrizen und tatsächliche native VST3-Ausgaben ergänzen die0-Sample-Hostmeldung; ein erster Impulsanteil allein wird nicht als Beweis verwendet.
