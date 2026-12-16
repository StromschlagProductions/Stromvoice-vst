> Aktuelle integrierte Hörtestfassung: [Stromvoice v0.4 DEV](../../README.md), gleicher Stromvoice-Name und gleiche VST3-IDs. Dieser Ordner dokumentiert den vorangegangenen isolierten Untersuchungsstand.

# Stromvoice De-Reverb LAB R1 · v0.1 DEV

Separate experimentelle VST3 zur direkten Hörprüfung am Mikrofon. Verwendet die breitbandige, zusätzlich sprachgeschützte R1-Variante aus der Untersuchung. **Der Algorithmus ist unverändert experimentell: Leise Sprachstellen können mit abgesenkt werden.** Die bisherige Stromvoice-v0.3-VST3 wird nicht ersetzt und bleibt unverändert. Kein offizielles Release.

## Downloads

- [Windows x64 VST3](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/research/dereverb-lab-r1/downloads/Stromvoice-DeReverb-LAB-R1-Windows-x64-VST3.zip)
- [Vollständiger Quellstand inklusive JUCE](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/research/dereverb-lab-r1/downloads/Stromvoice-DeReverb-LAB-R1-Source.zip)
- [SHA256](https://github.com/StromschlagProductions/Stromvoice-vst/raw/refs/heads/research/dereverb-lab-r1/downloads/SHA256SUMS-DeReverb-LAB-R1.txt)

## Windows installieren

Das Windows-x64-ZIP vollständig entpacken. Den ganzen Ordner **Stromvoice De-Reverb LAB R1.vst3** einschließlich Contents nach `C:\Program Files\Common Files\VST3\` kopieren. Studio One neu starten beziehungsweise Plugins neu scannen. Unter **Stromschlag Audio → Stromvoice De-Reverb LAB R1** laden. Den vorhandenen Ordner `Stromvoice.vst3` behalten.

## Ausprobieren

1. Für den ersten Vergleich LAB allein auf einer Sprachspur beziehungsweise am Mikrofoneingang verwenden. In Studio One das Eingangsmonitoring einschalten. LAB ist ein Effektplugin und kein eigenständiges Aufnahmeprogramm.
2. Start bei **0 %**: Originalsignal. Mit 25–50 % beginnen und mit 0 % vergleichen. Doppelklick auf den Regler setzt 0 %; der Wert lässt sich auch direkt eingeben.
3. Besonders Hallfahnen, leise Silben, Wortenden, S/F/Sch-Laute, Atem und gehaltene Vokale prüfen. Mehr Reduktion kann Sprache abschwächen.
4. **REMOVED** hört den tatsächlich entfernten Anteil ohne Lautheitsnormalisierung ab. Bei 0 % ist dieser Anteil stumm. Nach der Diagnose REMOVED ausschalten.
5. **BYPASS** liefert das Original nach kurzer Überblendung, auch bei aktiviertem REMOVED.

LAB enthält nur den zusätzlichen Hallprototyp. CLEAN, ENHANCE, DYNAMICS und der Low Cut gehören weiterhin zur bisherigen Stromvoice-VST3. Bei Kombination mit anderen Effekten deren Wechselwirkungen gezielt abhören. Die im Untersuchungsbericht getestete interne Einfügestelle zwischen De-Esser und Dynamics lässt sich durch zwei separate Plugins nicht exakt nachbilden.

Mono/Stereo, float32/float64, tatsächliche und gemeldete zusätzliche Transportlatenz 0 Samples. Ein Regler, Standard 0 %, skalierbare LIVE-SERIES-Oberfläche von 75–200 %. Eigene Plugin- und Parameterkennungen; bestehende Stromvoice-Projekte werden dadurch nicht umgestellt. Der entfernte Anteil und Bypass sind Diagnose-/Vergleichsschalter dieses LAB-Plugins.

## Source und Nachweise

CMake-Projekt unter `research/dereverb-lab`, JUCE 8.0.9. [Testprotokoll](TESTPROTOKOLL.md), [Build- und Binärnachweis](BUILDINFO.json) und [Windows-Ansichten](screenshots/) gehören zur Testfassung. Vollständiges zugehöriges Quellpaket und SHA256 werden mit der Windows-Testfassung bereitgestellt. Ursprüngliche Untersuchung: [R1-Bericht](../dereverb/BERICHT.md). Die LAB-Ausgabe ist eine zusätzliche Hörhilfe; sie ist keine Freigabe zur Integration des Prototyps in die reguläre Stromvoice-Oberfläche.

```sh
cmake -S research/dereverb-lab -B build-lab -DCMAKE_BUILD_TYPE=Release
cmake --build build-lab --config Release --parallel 3
ctest --test-dir build-lab -C Release --output-on-failure -V
```

Windows: bei Bedarf `-A x64`. Linux-Tests benötigen ein X-Display, z. B. Xvfb. Für Source-/Asset-Lizenzen siehe ../../LICENSE, ../../THIRD_PARTY.md und ../dereverb/ATTRIBUTION.md. Nach Auslieferung Entwicklungsstopp bis zur praktischen Rückmeldung.
