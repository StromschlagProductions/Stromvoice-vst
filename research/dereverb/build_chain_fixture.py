"""Generate an ISOLATED insertion experiment; never writes production Source/.
The original CLEAN/DYNAMICS detectors and calibration input remain before the stage.
"""
import hashlib, json, pathlib, sys
here=pathlib.Path(__file__).resolve().parent
root=here.parents[1]
manifest=json.loads((here/'base-source-sha256.json').read_text(encoding='utf-8'))
for name,digest in manifest.items():
    # Git on Windows may materialize CRLF; pin the logical LF source, not checkout EOL settings.
    source=(root/name).read_bytes().replace(b'\r\n',b'\n')
    assert hashlib.sha256(source).hexdigest()==digest, 'Baseline changed: '+name
text=(root/'Source/VoiceEngine.h').read_text(encoding='utf-8')
needle='    Monitor monitor;'
assert text.count(needle)==1
text=text.replace(needle,'''    bool researchEnabled = false;
    dereverb::Prototype researchStage;
    void configureResearch(int channels, dereverb::Method method, double percent)
    {
        researchStage.prepare(sampleRate(), channels, method);
        researchStage.setAmount(percent);
        researchEnabled = true;
    }
'''+needle)
needle='            for (int c = 0; c < channels; ++c)\n            {\n                const double deProcessed'
assert text.count(needle)==1
text=text.replace(needle,'''            std::array<double,2> researchInput{}, researchOutput{};
            for (int c=0;c<channels;++c)
                researchInput[size_t(c)] = x[size_t(c)] + (highGain-1)*hf[size_t(c)];
            if (researchEnabled) researchStage.tick(researchInput.data(),researchOutput.data());
            else researchOutput = researchInput;
'''+needle)
needle='const double processed = deProcessed * amplitude;'
assert text.count(needle)==1
text=text.replace(needle,'const double processed = researchOutput[size_t(c)] * amplitude;')
pathlib.Path(sys.argv[1]).write_text('#include "Prototype.h"\n'+text,encoding='utf-8')
