# Stromvoice 1.1 · Upgrade

Bisherigen kompletten Stromvoice.vst3-Ordner und Projekt sichern, Host schließen, neuen gleichnamigen Bundle-Ordner kopieren und neu scannen. Hersteller/Produkt/Bündel/VST3-CIDs und die bisherigen sieben Parameter-IDs, Wertebereiche, Defaults, Automationsreihenfolgen bleiben erhalten. Keine umbenannte Zweitinstallation.

Achter Parameter **sv_broadcast**, Bool, DefaultAUS, angehängt. Neues Zustandsschema6; Kalibriermodell7 und seine38 Felder unverändert. Alte Zustände Schema1–5 laden mit BROADCAST AUS, auch wenn davor im aktuellen Plugin EIN gewählt war. v1.0-Modell7-Profile bleiben vollständig erhalten; kein neuer Lernzwang durch das Upgrade. Frühere Migrationen bleiben bestehen. Fenstergröße/Skalierung werden unverändert geladen.

BROADCAST AUS reproduziert bei gleichen Profilen/Parametern den v1.0-Signalweg sampleweise. Neue Zustände mit gespeichertem Broadcast-Schalter werden in1.1 gespeichert/geladen und automatisiert. Ein älteres Plugin versteht Schema6 nicht: Für Rückkehr zu1.0 das gesicherte ursprüngliche Projekt benutzen. Das öffentliche v1.0-Release wird nicht verändert.
