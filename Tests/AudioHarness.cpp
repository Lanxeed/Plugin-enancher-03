#include "PluginProcessor.h"
#include <juce_audio_formats/juce_audio_formats.h>

#include <cmath>
#include <iostream>
#include <random>
#include <string>
#include <vector>

namespace
{
int gFails = 0;
int gWarns = 0;

void report(bool ok, const std::string& msg, bool warnOnly = false)
{
    if (ok)
        std::cout << "PASS: " << msg << std::endl;
    else if (warnOnly)
    {
        std::cout << "WARN: " << msg << std::endl;
        ++gWarns;
    }
    else
    {
        std::cerr << "FAIL: " << msg << std::endl;
        ++gFails;
    }
}

float db(float g) { return 20.0f * std::log10(std::max(g, 1.0e-12f)); }
float gain(float d) { return std::pow(10.0f, d / 20.0f); }

void setF(DistraxProcessor& p, const char* id, float v)
{
    if (auto* param = p.getAPVTS().getParameter(id))
        param->setValueNotifyingHost(param->convertTo0to1(v));
}
void setB(DistraxProcessor& p, const char* id, bool on)
{
    if (auto* param = p.getAPVTS().getParameter(id))
        param->setValueNotifyingHost(on ? 1.0f : 0.0f);
}
void setC(DistraxProcessor& p, const char* id, int i)
{
    if (auto* param = p.getAPVTS().getParameter(id))
        param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(i)));
}

void allStages(DistraxProcessor& p, bool on)
{
    setB(p, "inputOn", on);
    setB(p, "deNoiseOn", on);
    setB(p, "deReverbOn", on);
    setB(p, "transientOn", on);
    setB(p, "enhanceOn", on);
    setB(p, "stereoOn", on);
}

struct Metrics
{
    float peak = 0, rms = 0, dc = 0, maxDelta = 0, corr = 1;
    int spikes = 0;
    bool finite = true;
};

Metrics measure(const juce::AudioBuffer<float>& b, int start = 0, int count = -1)
{
    Metrics m;
    const int n = count < 0 ? b.getNumSamples() - start : count;
    double sum = 0, sumSq = 0, lr = 0, l2 = 0, r2 = 0;
    float prev = 0;
    for (int i = 0; i < n; ++i)
    {
        const float l = b.getSample(0, start + i);
        const float r = b.getNumChannels() > 1 ? b.getSample(1, start + i) : l;
        if (! std::isfinite(l) || ! std::isfinite(r))
            m.finite = false;
        m.peak = std::max(m.peak, std::max(std::abs(l), std::abs(r)));
        sum += l;
        sumSq += 0.5 * (l * l + r * r);
        lr += l * r;
        l2 += l * l;
        r2 += r * r;
        if (i > 0)
        {
            const float d = std::abs(l - prev);
            m.maxDelta = std::max(m.maxDelta, d);
            if (d > 0.35f)
                ++m.spikes;
        }
        prev = l;
    }
    m.rms = n > 0 ? static_cast<float>(std::sqrt(sumSq / n)) : 0;
    m.dc = n > 0 ? static_cast<float>(sum / n) : 0;
    m.corr = (l2 > 1e-12 && r2 > 1e-12) ? static_cast<float>(lr / std::sqrt(l2 * r2)) : 1;
    return m;
}

float bandEnergy(const juce::AudioBuffer<float>& b, double sr, float lo, float hi, int start, int count)
{
    // Goertzel-ish coarse DFT bins
    double e = 0;
    const int n = count;
    const int k0 = std::max(1, static_cast<int>(lo * n / sr));
    const int k1 = std::min(n / 2 - 1, static_cast<int>(hi * n / sr));
    for (int k = k0; k <= k1; ++k)
    {
        double re = 0, im = 0;
        for (int i = 0; i < n; ++i)
        {
            const float w = 0.5f - 0.5f * std::cos(2.0f * 3.14159265f * i / std::max(1, n - 1));
            const float x = b.getSample(0, start + i) * w;
            const float ph = 2.0f * 3.14159265f * k * i / n;
            re += x * std::cos(ph);
            im -= x * std::sin(ph);
        }
        e += re * re + im * im;
    }
    return static_cast<float>(std::sqrt(e) / std::max(1, n));
}

void addNoise(juce::AudioBuffer<float>& b, float amp, uint32_t seed)
{
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> dist(-amp, amp);
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i)
            b.addSample(c, i, dist(rng));
}

void addReverb(juce::AudioBuffer<float>& b, double sr, float decaySec, float mix)
{
    const int delay = std::max(1, static_cast<int>(0.037 * sr));
    const float fb = std::pow(0.001f, 1.0f / std::max(1.0f, decaySec * static_cast<float>(sr) / delay));
    for (int c = 0; c < b.getNumChannels(); ++c)
    {
        std::vector<float> z(static_cast<size_t>(delay), 0.0f);
        int idx = 0;
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const float dry = b.getSample(c, i);
            const float wet = z[static_cast<size_t>(idx)];
            z[static_cast<size_t>(idx)] = dry + wet * fb;
            idx = (idx + 1) % delay;
            b.setSample(c, i, dry * (1.0f - mix) + wet * mix);
        }
    }
}

juce::AudioBuffer<float> makeVoice(double sr, double seconds)
{
    const int n = static_cast<int>(sr * seconds);
    juce::AudioBuffer<float> b(2, n);
    b.clear();
    for (int i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i / sr);
        const bool pause = std::fmod(t, 1.2f) > 0.85f;
        float s = 0;
        if (! pause)
        {
            const float f = 196.0f + 20.0f * std::sin(2 * 3.14159265f * 0.4f * t);
            s = 0.18f * std::sin(2 * 3.14159265f * f * t)
              + 0.08f * std::sin(2 * 3.14159265f * f * 2 * t)
              + 0.04f * std::sin(2 * 3.14159265f * f * 3 * t);
        }
        if (std::fmod(t, 0.9f) < 0.06f)
            s += 0.12f * std::sin(2 * 3.14159265f * 6800.0f * t);
        b.setSample(0, i, s);
        b.setSample(1, i, s * 0.96f);
    }
    addNoise(b, gain(-42.0f), 11);
    addReverb(b, sr, 0.55f, 0.28f);
    return b;
}

juce::AudioBuffer<float> makeDrums(double sr, double seconds)
{
    const int n = static_cast<int>(sr * seconds);
    juce::AudioBuffer<float> b(2, n);
    b.clear();
    std::mt19937 rng(22);
    std::uniform_real_distribution<float> nse(-1.0f, 1.0f);
    for (int i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i / sr);
        float s = 0;
        const float beat = std::fmod(t, 0.5f);
        if (beat < 0.08f)
            s += 0.55f * std::sin(2 * 3.14159265f * 58.0f * t) * std::exp(-beat * 28.0f);
        const float sn = std::fmod(t + 0.25f, 0.5f);
        if (sn < 0.06f)
            s += 0.28f * nse(rng) * std::exp(-sn * 40.0f);
        if (std::fmod(t, 0.125f) < 0.02f)
            s += 0.08f * nse(rng);
        b.setSample(0, i, s);
        b.setSample(1, i, s * 0.92f + 0.02f * nse(rng));
    }
    addNoise(b, gain(-44.0f), 33);
    addReverb(b, sr, 0.4f, 0.22f);
    return b;
}

juce::AudioBuffer<float> makeBass(double sr, double seconds)
{
    const int n = static_cast<int>(sr * seconds);
    juce::AudioBuffer<float> b(2, n);
    for (int i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i / sr);
        const float f = (std::fmod(t, 1.0f) < 0.5f) ? 55.0f : 73.4f;
        const float s = 0.28f * std::sin(2 * 3.14159265f * f * t)
                      + 0.10f * std::sin(2 * 3.14159265f * f * 2 * t)
                      + 0.04f * std::sin(2 * 3.14159265f * 180.0f * t);
        b.setSample(0, i, s);
        b.setSample(1, i, 0.92f * std::sin(2 * 3.14159265f * f * t + 0.35f));
    }
    addNoise(b, gain(-48.0f), 44);
    return b;
}

juce::AudioBuffer<float> makeOther(double sr, double seconds)
{
    const int n = static_cast<int>(sr * seconds);
    juce::AudioBuffer<float> b(2, n);
    for (int i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i / sr);
        const float chord = 0.10f * std::sin(2 * 3.14159265f * 261.6f * t)
                          + 0.08f * std::sin(2 * 3.14159265f * 329.6f * t)
                          + 0.07f * std::sin(2 * 3.14159265f * 392.0f * t)
                          + 0.05f * std::sin(2 * 3.14159265f * 523.3f * t);
        b.setSample(0, i, chord);
        b.setSample(1, i, -0.55f * chord); // partial phase cancellation
    }
    addReverb(b, sr, 0.7f, 0.25f);
    addNoise(b, gain(-46.0f), 55);
    return b;
}

juce::AudioBuffer<float> processAll(DistraxProcessor& proc, const juce::AudioBuffer<float>& in, int block)
{
    juce::AudioBuffer<float> out(in.getNumChannels(), in.getNumSamples());
    out.clear();
    juce::MidiBuffer midi;
    int pos = 0;
    while (pos < in.getNumSamples())
    {
        const int n = std::min(block, in.getNumSamples() - pos);
        juce::AudioBuffer<float> chunk(in.getNumChannels(), n);
        for (int c = 0; c < in.getNumChannels(); ++c)
            chunk.copyFrom(c, 0, in, c, pos, n);
        proc.processBlock(chunk, midi);
        for (int c = 0; c < in.getNumChannels(); ++c)
            out.copyFrom(c, pos, chunk, c, 0, n);
        pos += n;
    }
    return out;
}

bool writeWav(const juce::File& file, const juce::AudioBuffer<float>& b, double sr)
{
    file.deleteFile();
    juce::WavAudioFormat fmt;
    std::unique_ptr<juce::FileOutputStream> stream(file.createOutputStream());
    if (stream == nullptr)
        return false;
    std::unique_ptr<juce::AudioFormatWriter> writer(fmt.createWriterFor(stream.get(), sr, static_cast<unsigned>(b.getNumChannels()), 24, {}, 0));
    if (writer == nullptr)
        return false;
    stream.release();
    return writer->writeFromAudioSampleBuffer(b, 0, b.getNumSamples());
}

juce::AudioBuffer<float> concatStereo(const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b)
{
    juce::AudioBuffer<float> o(2, a.getNumSamples() + b.getNumSamples());
    for (int c = 0; c < 2; ++c)
    {
        o.copyFrom(c, 0, a, std::min(c, a.getNumChannels() - 1), 0, a.getNumSamples());
        o.copyFrom(c, a.getNumSamples(), b, std::min(c, b.getNumChannels() - 1), 0, b.getNumSamples());
    }
    return o;
}
}

int main(int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File outDir = argc > 1 ? juce::File(argv[1]) : juce::File::getCurrentWorkingDirectory();
    outDir.createDirectory();

    const double rates[] = { 44100.0, 48000.0 };
    const int blocks[] = { 64, 256, 512, 1024 };

    for (double sr : rates)
    {
        for (int block : blocks)
        {
            DistraxProcessor proc;
            proc.setPlayConfigDetails(2, 2, sr, block);
            proc.prepareToPlay(sr, block);
            proc.applyProfileRecommendations(0);
            auto voice = makeVoice(sr, 1.5);
            auto out = processAll(proc, voice, block);
            auto m = measure(out);
            report(m.finite, "finite voice sr=" + std::to_string(static_cast<int>(sr)) + " block=" + std::to_string(block));
            report(m.peak < 1.2f, "voice peak bounded sr=" + std::to_string(static_cast<int>(sr)));
        }
    }

    const double sr = 48000.0;
    DistraxProcessor proc;
    proc.setPlayConfigDetails(2, 2, sr, 256);
    proc.prepareToPlay(sr, 256);

    auto voice = makeVoice(sr, 3.0);
    auto drums = makeDrums(sr, 3.0);
    auto bass = makeBass(sr, 3.0);
    auto other = makeOther(sr, 3.0);

    // Bypass transparency on real audio
    allStages(proc, false);
    setF(proc, "globalMix", 1.0f);
    setF(proc, "inputGain", 0.0f);
    setF(proc, "outputGain", 0.0f);
    setC(proc, "channelMode", 2);
    auto bypassed = processAll(proc, voice, 256);
    float maxDiff = 0;
    for (int i = 0; i < voice.getNumSamples(); ++i)
        maxDiff = std::max(maxDiff, std::abs(bypassed.getSample(0, i) - voice.getSample(0, i)));
    report(maxDiff < 1.0e-4f, "bypass transparent on voice stem, maxDiff=" + std::to_string(maxDiff));

    // Profile defaults + process each stem
    struct Stem { const char* name; juce::AudioBuffer<float>* buf; int profile; };
    Stem stems[] = { { "voice", &voice, 0 }, { "drums", &drums, 2 }, { "bass", &bass, 4 }, { "other", &other, 7 } };
    juce::AudioBuffer<float> voiceWet, drumsWet;
    for (auto& st : stems)
    {
        proc.prepareToPlay(sr, 256);
        allStages(proc, true);
        setC(proc, "profile", st.profile);
        proc.applyProfileRecommendations(st.profile);
        setC(proc, "soundMode", st.profile == 4 || st.profile == 2 ? 1 : 0);
        setB(proc, "deEssOn", st.profile == 0);
        auto wet = processAll(proc, *st.buf, 256);
        auto mi = measure(*st.buf);
        auto mo = measure(wet);
        std::cout << "STEM " << st.name << " inRMS=" << db(mi.rms) << "dB outRMS=" << db(mo.rms)
                  << "dB peak=" << mo.peak << " dc=" << mo.dc << " corr " << mi.corr << " -> " << mo.corr << std::endl;
        report(mo.finite, std::string(st.name) + " finite");
        report(std::abs(mo.dc) < 0.01f, std::string(st.name) + " DC small (" + std::to_string(mo.dc) + ")");
        report(std::abs(db(mo.rms) - db(mi.rms)) < 8.0f, std::string(st.name) + " loudness jump < 8 dB");
        if (std::string(st.name) == "voice") voiceWet = wet;
        if (std::string(st.name) == "drums") drumsWet = wet;
    }

    // De-noise: pause noise floor
    proc.prepareToPlay(sr, 256);
    allStages(proc, false);
    setB(proc, "deNoiseOn", true);
    setF(proc, "deNoiseAmount", 0.7f);
    setF(proc, "deNoiseFloor", -42.0f);
    setF(proc, "deNoiseMix", 1.0f);
    auto voiceDn = processAll(proc, voice, 256);
    const int pauseStart = static_cast<int>(0.95 * sr);
    const int pauseLen = static_cast<int>(0.25 * sr);
    const float pauseIn = measure(voice, pauseStart, pauseLen).rms;
    const float pauseOut = measure(voiceDn, pauseStart, pauseLen).rms;
    const int noteStart = static_cast<int>(0.2 * sr);
    const float noteIn = measure(voice, noteStart, pauseLen).rms;
    const float noteOut = measure(voiceDn, noteStart, pauseLen).rms;
    std::cout << "DENOISE pause " << db(pauseIn) << " -> " << db(pauseOut)
              << " note " << db(noteIn) << " -> " << db(noteOut) << std::endl;
    report(pauseOut < pauseIn * 0.85f, "de-noise lowers pause floor");
    report(noteOut > noteIn * 0.45f, "de-noise does not chop the sung note");

    // De-reverb: tail vs attack
    proc.prepareToPlay(sr, 256);
    allStages(proc, false);
    setB(proc, "deReverbOn", true);
    setF(proc, "deReverbAmount", 0.7f);
    auto drumsDr = processAll(proc, drums, 256);
    const int hit = static_cast<int>(0.02 * sr);
    const int tail = static_cast<int>(0.18 * sr);
    const float atkIn = measure(drums, hit, 800).peak;
    const float atkOut = measure(drumsDr, hit, 800).peak;
    const float tailIn = measure(drums, tail, 2000).rms;
    const float tailOut = measure(drumsDr, tail, 2000).rms;
    std::cout << "DEREVERB attack peak " << atkIn << " -> " << atkOut
              << " tail rms " << db(tailIn) << " -> " << db(tailOut) << std::endl;
    report(tailOut < tailIn * 0.95f, "de-reverb reduces tail energy");
    report(atkOut > atkIn * 0.55f, "de-reverb keeps drum attack");

    // Transients
    proc.prepareToPlay(sr, 256);
    allStages(proc, false);
    setB(proc, "transientOn", true);
    setF(proc, "transientAmount", 0.7f);
    auto drumsTr = processAll(proc, drums, 256);
    const float trAtk = measure(drumsTr, hit, 800).peak;
    std::cout << "TRANSIENT attack " << atkIn << " -> " << trAtk << std::endl;
    report(trAtk >= atkIn * 0.98f, "transient enhancer does not weaken attack");
    report(measure(drumsTr).peak < 1.3f, "transient enhancer stays bounded");

    // De-ess
    proc.prepareToPlay(sr, 256);
    allStages(proc, false);
    setB(proc, "enhanceOn", true);
    setB(proc, "deEssOn", true);
    setF(proc, "deEssThreshold", 0.7f);
    setF(proc, "enhanceAmount", 0.2f);
    setC(proc, "profile", 0);
    auto sib = voice;
    // isolate a sibilance burst around t=0.0-0.06 of each 0.9s... use first burst
    auto voiceDe = processAll(proc, sib, 256);
    const int sibStart = 100;
    const int sibLen = static_cast<int>(0.05 * sr);
    const float sibIn = bandEnergy(voice, sr, 6000, 8000, sibStart, sibLen);
    const float sibOut = bandEnergy(voiceDe, sr, 6000, 8000, sibStart, sibLen);
    const float bodyIn = bandEnergy(voice, sr, 200, 800, static_cast<int>(0.2 * sr), 2048);
    const float bodyOut = bandEnergy(voiceDe, sr, 200, 800, static_cast<int>(0.2 * sr), 2048);
    std::cout << "DEESS sib " << sibIn << " -> " << sibOut << " body " << bodyIn << " -> " << bodyOut << std::endl;
    report(sibOut < sibIn * 0.98f, "de-ess reduces 6-8 kHz burst", true);
    report(bodyOut > bodyIn * 0.5f, "de-ess does not gut vocal body");

    // HEAT vs PURE loudness
    proc.prepareToPlay(sr, 256);
    allStages(proc, false);
    setB(proc, "enhanceOn", true);
    setC(proc, "soundMode", 0);
    auto pure = processAll(proc, bass, 256);
    proc.prepareToPlay(sr, 256);
    setC(proc, "soundMode", 1);
    setF(proc, "drive", 0.45f);
    auto heat = processAll(proc, bass, 256);
    std::cout << "PURE rms " << db(measure(pure).rms) << " HEAT rms " << db(measure(heat).rms) << std::endl;
    report(std::abs(db(measure(heat).rms) - db(measure(pure).rms)) < 6.0f, "HEAT vs PURE loudness within 6 dB");
    report(std::abs(measure(heat).dc) < 0.01f, "HEAT DC blocked");

    // Stereo phase
    proc.prepareToPlay(sr, 256);
    allStages(proc, false);
    setB(proc, "stereoOn", true);
    setF(proc, "phaseFix", 0.9f);
    setF(proc, "stereoWidth", 0.5f);
    setC(proc, "channelMode", 2);
    auto otherFixed = processAll(proc, other, 256);
    const float corrIn = measure(other).corr;
    const float corrOut = measure(otherFixed).corr;
    std::cout << "PHASE corr " << corrIn << " -> " << corrOut << std::endl;
    report(corrOut > corrIn + 0.05f, "phase fix improves negative correlation");

    // Mono input
    proc.setPlayConfigDetails(1, 1, sr, 256);
    proc.prepareToPlay(sr, 256);
    allStages(proc, true);
    juce::AudioBuffer<float> mono(1, voice.getNumSamples());
    mono.copyFrom(0, 0, voice, 0, 0, voice.getNumSamples());
    auto monoOut = processAll(proc, mono, 256);
    report(measure(monoOut).finite, "mono stem finite");

    // Quiet and hot
    proc.setPlayConfigDetails(2, 2, sr, 256);
    proc.prepareToPlay(sr, 256);
    auto quiet = voice;
    quiet.applyGain(gain(-45.0f) / std::max(measure(voice).rms, 1.0e-6f));
    auto hot = voice;
    hot.applyGain(gain(3.0f) / std::max(measure(voice).peak, 1.0e-6f));
    allStages(proc, true);
    report(measure(processAll(proc, quiet, 128)).finite, "quiet stem finite");
    proc.prepareToPlay(sr, 256);
    auto hotOut = processAll(proc, hot, 128);
    report(measure(hotOut).finite && measure(hotOut).peak <= 1.05f, "hot stem limited");

    // Live switching click test
    proc.prepareToPlay(sr, 64);
    allStages(proc, true);
    juce::AudioBuffer<float> switched(2, static_cast<int>(sr * 2.0));
    juce::MidiBuffer midi;
    int pos = 0;
    int block = 64;
    int step = 0;
    float maxSwitchDelta = 0;
    float prev = 0;
    while (pos < switched.getNumSamples())
    {
        const int n = std::min(block, switched.getNumSamples() - pos);
        juce::AudioBuffer<float> chunk(2, n);
        for (int c = 0; c < 2; ++c)
            chunk.copyFrom(c, 0, voice, c, pos % voice.getNumSamples(), n);
        if (pos % 2048 < 64)
        {
            setC(proc, "profile", step % 8);
            proc.applyProfileRecommendations(step % 8);
            setC(proc, "soundMode", step % 2);
            setB(proc, "deEssOn", (step % 2) == 0);
            setB(proc, "deNoiseOn", (step % 3) != 0);
            setB(proc, "enhanceOn", (step % 4) != 0);
            setF(proc, "globalMix", (step % 5) == 0 ? 0.0f : 1.0f);
            if ((step % 6) == 0) setB(proc, "deNoiseListen", true); else setB(proc, "deNoiseListen", false);
            ++step;
        }
        proc.processBlock(chunk, midi);
        for (int i = 0; i < n; ++i)
        {
            const float x = chunk.getSample(0, i);
            switched.setSample(0, pos + i, x);
            switched.setSample(1, pos + i, chunk.getNumChannels() > 1 ? chunk.getSample(1, i) : x);
            if (pos + i > 0)
                maxSwitchDelta = std::max(maxSwitchDelta, std::abs(x - prev));
            prev = x;
        }
        pos += n;
    }
    auto sw = measure(switched);
    std::cout << "SWITCH maxDelta=" << maxSwitchDelta << " spikes=" << sw.spikes << " peak=" << sw.peak << std::endl;
    report(sw.finite, "live switching finite");
    report(maxSwitchDelta < 0.55f, "live switching max sample delta < 0.55 (got " + std::to_string(maxSwitchDelta) + ")");

    // Global mix phase: 50% mix of HPF path vs dry on a low sine should not collapse
    proc.prepareToPlay(sr, 256);
    allStages(proc, false);
    setB(proc, "inputOn", true);
    setF(proc, "hpfHz", 80.0f);
    setF(proc, "globalMix", 0.5f);
    juce::AudioBuffer<float> sine(2, static_cast<int>(sr));
    for (int i = 0; i < sine.getNumSamples(); ++i)
    {
        const float s = 0.2f * std::sin(2 * 3.14159265f * 110.0f * static_cast<float>(i) / static_cast<float>(sr));
        sine.setSample(0, i, s);
        sine.setSample(1, i, s);
    }
    auto mixed = processAll(proc, sine, 256);
    const float dryRms = measure(sine, 2000, 8000).rms;
    const float mixRms = measure(mixed, 2000, 8000).rms;
    std::cout << "MIX50 dryRMS=" << dryRms << " mixRMS=" << mixRms << std::endl;
    report(mixRms > dryRms * 0.55f, "50% global mix does not phase-cancel the low sine");

    // Analyze calibration
    for (auto& st : stems)
    {
        proc.prepareToPlay(sr, 512);
        allStages(proc, true);
        setC(proc, "profile", st.profile);
        proc.startAnalyze();
        processAll(proc, *st.buf, 512);
        // pump timer
        juce::MessageManager::getInstance()->runDispatchLoopUntil(80);
        const float inG = proc.getAPVTS().getRawParameterValue("inputGain")->load();
        const float dn = proc.getAPVTS().getRawParameterValue("deNoiseAmount")->load();
        const float floor = proc.getAPVTS().getRawParameterValue("deNoiseFloor")->load();
        const float dr = proc.getAPVTS().getRawParameterValue("deReverbAmount")->load();
        const float tr = proc.getAPVTS().getRawParameterValue("transientAmount")->load();
        const float en = proc.getAPVTS().getRawParameterValue("enhanceAmount")->load();
        std::cout << "ANALYZE " << st.name << " in=" << inG << " dn=" << dn << " floor=" << floor
                  << " dr=" << dr << " tr=" << tr << " en=" << en << std::endl;
        report(std::isfinite(inG) && std::abs(inG) <= 12.0f, std::string("analyze ") + st.name + " input gain sane");
        report(floor > -80.0f && floor < -28.0f, std::string("analyze ") + st.name + " floor musical (" + std::to_string(floor) + ")");
        report(dn >= 0.12f && dn <= 0.78f, std::string("analyze ") + st.name + " denoise amount bounded");
    }

    // Meters
    proc.prepareToPlay(sr, 256);
    allStages(proc, true);
    processAll(proc, drums, 256);
    const float vu = proc.getEngine().getVuLeft();
    const float gr = proc.getEngine().getGainReduction();
    std::cout << "METER vu=" << vu << " gr=" << gr << " corr=" << proc.getEngine().getCorrelation() << std::endl;
    report(vu > 0.001f && vu < 1.5f, "VU responds to drums");
    report(gr >= 0.0f && gr <= 1.0f, "GR meter in range");

    // Before/after WAVs
    if (voiceWet.getNumSamples() > 0)
    {
        auto cmp = concatStereo(voice, voiceWet);
        report(writeWav(outDir.getChildFile("distrax03-voice-before-after.wav"), cmp, sr), "wrote voice before/after wav");
    }
    if (drumsWet.getNumSamples() > 0)
    {
        auto cmp = concatStereo(drums, drumsWet);
        report(writeWav(outDir.getChildFile("distrax03-drums-before-after.wav"), cmp, sr), "wrote drums before/after wav");
    }

    std::cout << "Harness fails=" << gFails << " warns=" << gWarns << std::endl;
    return gFails == 0 ? 0 : 1;
}
