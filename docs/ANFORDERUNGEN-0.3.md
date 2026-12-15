# Stromvoice v0.3 DEV – praktische Rückmeldung zu 0.2 korrigieren

Grundlage: dev/0.2.

- Input/Output: eindeutige Plus/Minus-Klickbedienung mit 0,5 dB pro Klick, Wiederholung bei gedrückter Taste und direkte Zahleneingabe. Normale Klicks dürfen nicht wirkungslos erscheinen. Tatsächliche Mausbedienung prüfen.
- CLEAN: stärkere maximale Absenkung etablierter Sprechpausen. Angeschnittene Silben, Wortenden und leise Sprache besser schützen; nicht nur die Schwelle erhöhen. Verrauschte Sprache, Atempausen und leise Satzenden prüfen. Keine Rauschunterdrückung gleichzeitig mit Sprache behaupten.
- De-Esser: Lernschwelle, Frequenzwahl und tatsächlichen Detektor gemeinsam prüfen. ENHANCE-Höhenanhebung berücksichtigen. Deutlich zischende reale Sprachaufnahmen müssen bei hohem ENHANCE hörbar und messbar entschärft werden, ohne pauschal dumpf zu werden oder zu lispeln. Tatsächliche Reduktion korrekt anzeigen.
- DYNAMICS: feste Kompensation bis 5 dB durch aus LEARN abgeleiteten, begrenzten Ausgleich über den Reglerbereich ersetzen. Sprachlautheit möglichst halten, Pausenrauschen nicht hochregeln, natürliche Satzdynamik bewahren. Keine ständig nachregelnde Normalisierung.
- Mehrere reale Stimmen und Eingangspegel. Hörbeispiele und Messungen für 0/25/50/75/100 %. Sprachlautheit und Spitzenpegel getrennt auswerten.

Unverändert: 0 Samples zusätzliche Transportlatenz, bestehende IDs und Bedienphilosophie. Auslieferung als v0.3 DEV zur Hörabnahme; anschließend praktische Rückmeldung abwarten.

Weiterhin verbindlich: Low Cut 90 Hz ab Werk, LEARN 85–100 Hz, 24 dB/Oktave, kausaler Minimum-Phase-Butterworth vierter Ordnung über zwei Biquads; aktiv bei ENHANCE 0 % und vollständig im globalen Bypass umgangen. LIVE SERIES-Fußzeile mit kleinem vorangestellten v. Keine Änderung anderer Plugins, der Homepage, bestehender Bundles oder veröffentlichter Stromclip-Binärdateien.
