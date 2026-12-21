# Stromvoice 1.2 · Broadcast

## Signalfluss und Neutralität

Input → Low Cut → unverändertes DE-REVERB → unverändertes CLEAN → wählbare Klang-/Dynamikabstimmung → Output. AUS verwendet die normale Abstimmung (siehe [Technik](TECHNIK.md)). EIN verwendet eine eigene tonale Abstimmung mit derselben vollständigen Natural-Stufe und eigener Dynamik. Umschaltung über einen30-ms-Smoother zwischen zwei vollständig kausalen, aktuellen Wet-Samples. Beide Pfade führen keine Audiodaten verzögert zusammen. Während des Übergangs laufen beide; im stabilen AUS-Zustand bleibt die zusätzliche Stufe im Standby und wird vor neuem Einschalten ohne Allokation zurückgesetzt. Kein veralteter Phrasengain wird wieder eingeschaltet.

ENHANCE0 umgeht neue Tonformung und De-Essing. DYNAMICS0 deaktiviert den neuen Phrasenausgleich, die beiden Kompressionsgewinne und Makeup. Eingang/Low Cut/CLEAN/DE-REVERB/Output bleiben separat. Die globale Umgehung hat wie bisher einen eigenen geglätteten Übergang und ist am Endpunkt vollständig neutral.

## Tonformung

Sechs kausale Analysebänder um190/1000/400/1050/2800/6500 Hz messen relative Energien. Auf hinreichend anhaltender stimmhafter Aktivität werden fünf begrenzte Klangbänder angepasst: Stimmkörper um140–220 Hz, Mulm280–600 Hz, nasale Anteile1050 Hz, Präsenz2200–3400 Hz, dosiertes Air-Shelf7500 Hz. Zeiten35/220 ms für Energie;900 ms für EQ-Gain-Ziele. Keine starre Bass-/Höhenkurve auf jedes Signal. Die Formung bleibt stehen, wenn kein geeigneter stimmhafter Abschnitt vorliegt; sie fährt nicht jedem einzelnen S-Laut hinterher. Die bekannten LEARN-Daten liefern begrenzte Priorwerte und Frequenzen, sind keine Funktionsvoraussetzung.

Die vollständige bewährte Natural-Erkennung arbeitet hinter diesem tatsächlichen EQ, mit demselben begrenzten Zischband/Stimmreferenz-Verhältnis, Bandanteilsgewicht und schnellem Shelf. Kein zweiter De-Esser und keine zusätzliche dynamische Präsenzabsenkung. Der Regler steuert weiterhin Stärke0,8×ENHANCE/100; maximale Shelf-Tiefe11,2 dB bei100 %. Während erkannter Ereignisse wird ein breiteres Höhenband reduziert, nicht nur eine einzelne Frequenz.

Die goldene Kurve zeigt die tatsächlich verwendeten momentanen linearen EQ-Koeffizienten plus Low Cut und bildet beim Umschalten den komplexen Pfadübergang ab. Sie ist keine Darstellung der laufenden Kompression oder eines zeitinvarianten Gesamtfilters.

## Langsamer Phrasenausgleich und Pausenschutz

Feste Sprachreferenz ohne laufenden Normalisierer: Werkseinstellung−23 dBFS RMS, optional gelernter Sprachmedian (mit begrenztem Bereich). Maximal+4/−6 dB, proportional zum DYNAMICS-Regler; Anhebung maximal0,7 dB/s, Absenkung maximal2 dB/s, geglättet über1,8 s bzw.450 ms. Kurze leise Wortenden werden nicht auf einen festen Zielpegel hochgezogen.

Eine aktuelle und vergangenheitsbasierte Aktivitätsprüfung kombiniert Pegel gegenüber CLEAN-/Rauschreferenz, geglättete Energie8/70 ms,120 ms Phrasenqualifikation und 40 dicht gestaffelte normalisierte Periodizitätskorrelationen für Sprachgrundtöne60–400 Hz. Die feste Historie ist ausschließlich ein begrenzter **Detektor-Speicher**; kein Audiosample wird aus ihr an den Ausgang gegeben. Es gibt keine Audiofenster-Wartezeit. Stimmhafte Aktivität hält die positive Gain-Freigabe160 ms, mit15/90-ms-Übergängen für Anschlusslaute. Reines stationäres Rauschen erhält keinen stetigen Phrasengain-Aufbau. Die positive Gain-Freigabe benötigt auch ausreichende tatsächliche Energie hinter CLEAN/DE-REVERB; ein davor noch aktiver Sprachdetektor kann tief abgesenkte periodische Nachläufe nicht dauerhaft wieder verstärken. Die Schätzung wird durch unvoicierte Anschlusslaute und Pausen gehalten; ihre tatsächliche Anwendung blendet in Pausen zur Neutralität aus. Dadurch wird kein Rauschen als neue Zielphrase angelernt und Satzkontinuität bleibt erhalten. DYNAMICS0 schaltet den angewandten Gain vollständig aus.

Das ist eine heuristische Sprachaktivitätsprüfung, keine garantierte Stimm-/Störtrennung. Flüsternde, stark gerauschte oder dauerhaft unvoicierte Sprache kann weniger Phrasenausgleich erhalten. Periodische Störsignale können stimmähnlich sein. Bei sehr niedrigem Eingangspegel bewusst keine automatische unbegrenzte Verstärkung: Input korrekt aussteuern oder normales optionales LEARN verwenden.

## Körperkompression und Spitzen

Die langsame Körperstufe misst das tatsächliche Signal nach Klangformung und Natural. Ratio1:1 bis4:1; Referenzschwelle3–9 dB unter dem Sprachmedian, weiches6-dB-Knie, Attack24–12 ms, gainabhängiges Releaseab150 ms, maximal18 dB Reduktion. Der vorgeschaltete begrenzte Phrasengain wird im Detektor berücksichtigt.

Die zweite Stufe misst kurze Spitzen nach der rechnerisch bereits angewandten Körperabsenkung: Ratio1:1 bis8:1, Attack0,25 ms, Releaseab55 ms, maximal6 dB Reduktion. Die Schwelle folgt der Referenz mit eigener Begrenzung. Sie kann kurze geformte Spitzen zusätzlich reduzieren, benötigt keine Vorankündigung und kann den ersten unerwarteten Impuls nicht zuverlässig begrenzen. **Kein Lookahead- oder True-Peak-Limiter.** Keine Sättigung. Unerwartete Samplespitzen fängt seit v1.2 der gemeinsame Spitzenschutz am Ausgang ab.

Makeup ist ein eigener, vorhergesagter und begrenzter Anteil, maximal5,5 dB×DYNAMICS. Sprachfreigabe und aktuell tatsächlich angewandte Körperreduktion verhindern, dass fehlende Sprachfreigabe allein wegen eines festen Makeup-Werts Rauschen aufzieht. Phrasengain und Makeup bleiben separat protokolliert. COMP zeigt die tatsächlich angewandte Summe der beiden Kompressions-Gains; Diagnose-CSV zusätzlich beide Stufen, Phrasengain und Makeup. Eine höhere Anzeige allein gilt nicht als Wirkungsnachweis.

## Bewertung

Technische Regression, reale Sprachmessungen, pegelangeglichene Vergleichsdateien und Hörbeurteilung werden getrennt. Es besteht kein verlässlicher Audio-Abhörkanal dieser Ausführungsumgebung; keine menschliche Hörabnahme oder Studio-One-Prüfung wird behauptet. Kurze periodische/rauschhafte Fehlklassifikationen, sehr leise unvoicierte Enden und erste unerwartete Peaks bleiben Grenzen. Source- und Release-Asset-Testprotokolle nennen die tatsächlich ausgeführten Prüfungen.
