# Installation und kurzer Praxistest · v0.8 DEV

Plugin weiterhin **Stromvoice**, Bundle **Stromvoice.vst3**. Host schließen. Den bisherigen vollständigen Bundle-Ordner und eine Projektkopie sichern; dann den gleichnamigen Ordner unter `C:\Program Files\Common Files\VST3\Stromvoice.vst3` durch den aus dem Windows-ZIP ersetzen. Keine zweite umbenannte Kopie installieren. Neu scannen; Fußzeile **v0.8 DEV** prüfen.

1. Zunächst ohne LEARN: DE-REVERB/CLEAN/DYNAMICS 0, ENHANCE 0/25/50/75/100 %. Besonders normale Vokale zwischen scharfen Lauten, F/Sch, leise Wortenden und Rückkehr zur Brillanz prüfen. EQ und De-Esser teilen sich weiterhin den einen ENHANCE-Regler.
2. ENHANCE/CLEAN/DYNAMICS 0; DE-REVERB 0/25/50/75/100 %. Neue 50 % entsprechen alten 75 %. Maximalstellung ist eine Reserve, keine empfohlene Dauereinstellung. DE-REVERB benötigt **kein Anlernen**.
3. CLEAN und DYNAMICS wieder auf gewohnte Werte. Sprachansätze, Satzenden, Atem, kurze Pausen und einzelne Berührungsgeräusche prüfen. CLEAN reagiert weiterhin auf kurze laute Stöße; hier keine zuverlässige Stoßerkennung zugesagt.
4. Optional mit normalem Sprechen und natürlichen Pausen LEARN starten. Es kalibriert die übrigen Stufen und kann den De-Esser-Frequenzbereich anpassen, ist aber keine Voraussetzung. Übernommene alte Profile können einen optionalen Lernhinweis zeigen.
5. Ausgangsspitzen beobachten. Es gibt keinen Limiter: bei Bedarf Output senken, beispielsweise zunächst −3 dB. Float-Ausgänge können oberhalb 0 dBFS liegen. Globale Umgehung umgeht sämtliche Stufen und Input/Output.

Die privaten Hördateien sind mit einem festen Gain pro Datei angeglichen, ohne dynamische Normalisierung. Dateien mit `REMOVED` enthalten die tatsächlich veränderten Signalanteile; sie sind weder isolierter Hall noch isolierte S-Laute und wurden nicht künstlich hochgezogen. Rohdaten bewahren Originalpegel und Float-Spitzen. Persönliche Aufnahme und Vergleiche nicht veröffentlichen.

Sieben bestehende Parameter, IDs und Automationswerte bleiben erhalten. Alte DE-REVERB-Werte erhalten absichtlich die neue stärkere Wirkung. Neue Modell7-Kalibrierung nicht in ältere Stromvoice-Versionen zurückladen. Nach dieser DEV-Ausgabe Entwicklung bis zur praktischen Rückmeldung stoppen.
