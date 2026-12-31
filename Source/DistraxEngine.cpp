#include "DistraxEngine.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace distrax
{

void DistraxEngine::prepare(double sampleRate, int maxBlockSize, int numChannels)
{
    sr = sampleRate > 1000.0 ? sampleRate : 48000.0;
    maxBlock = std::max(16, maxBlockSize);
    channelsPrepared = std::max(1, std::min(2, numChannels));
    analyzeTarget = static_cast<int>(2.5 * sr);
    updateFilters();
    reset();
    inGainSm.reset(dbToGain(p.inputGainDb));
    outGainSm.reset(dbToGain(p.outputGainDb));
    mixSm.reset(p.globalMix);
    deNoiseAmtSm.reset(p.deNoiseAmount);
    deReverbAmtSm.reset(p.deReverbAmount);
    transAmtSm.reset(p.transientAmount);
    enhanceAmtSm.reset(p.enhanceAmount);
    widthSm.reset(p.stereoWidth);
    driveSm.reset(p.drive);
}

void DistraxEngine::reset()
{
    for (int c = 0; c < kMaxCh; ++c)
    {
        auto& s = ch[c];
        s.hpf.reset();
        s.lp1.reset(); s.hp1.reset();
        s.lp2.reset(); s.hp2.reset();
        s.lp3.reset(); s.hp3.reset();
        s.mud.reset();
        s.pultecBoost.reset();
        s.pultecCut.reset();
        s.deHarsh.reset();
        s.airShelf.reset();
        s.deEssBand.reset();
        s.exciteHp.reset();
        s.monoLp.reset();
        s.heatLp.z = 0.0f;
        s.dcBlock.reset();
        s.transFast.reset();
        s.transSlow.reset();
        s.deHarshEnv.reset();
        s.deEssEnv.reset();
        s.deEssFullEnv.reset();
        s.airEnv.reset();
        for (int b = 0; b < kBands; ++b)
        {
            s.bandEnv[b].reset();
            s.fastEnv[b].reset();
            s.slowEnv[b].reset();
            s.noiseFloor[b] = 1.0e-4f;
            s.deNoiseGain[b] = 1.0f;
            s.deReverbGain[b] = 1.0f;
            s.reverbPeak[b] = 0.0f;
            s.reverbHold[b] = 0;
        }
    }

    sideMonoLp.reset();
    corrEnvL.reset();
    corrEnvR.reset();
    corrEnvLR.reset();
    corrSmooth = 1.0f;
    corrL2 = corrR2 = corrLR = 0.0f;
    widthSmooth = 1.0f;
    vuZL = vuZR = 0.0f;
    grSmooth = 0.0f;
    monoDetect = 1.0f;
    monoBlend = 0.0f;
    analyzeProbe.heatLp.z = 0.0f;
    analyzeProbe.dcBlock.reset();
    analyzeProbe.lp1.reset(); analyzeProbe.hp1.reset();
    analyzeProbe.lp2.reset(); analyzeProbe.hp2.reset();
    analyzeProbe.lp3.reset(); analyzeProbe.hp3.reset();
}

void DistraxEngine::setParameters(const EngineParams& params)
{
    p = params;
    if (p.profile != applied.profile
        || std::abs(p.hpfHz - applied.hpfHz) > 0.05f
        || std::abs(p.lowEnd - applied.lowEnd) > 0.001f
        || std::abs(p.enhanceAmount - applied.enhanceAmount) > 0.001f
        || std::abs(p.monoMakerHz - applied.monoMakerHz) > 0.05f
        || std::abs(p.deNoiseRelease - applied.deNoiseRelease) > 0.0005f
        || std::abs(p.deReverbRelease - applied.deReverbRelease) > 0.0005f
        || p.soundMode != applied.soundMode)
    {
        filtersDirty = true;
    }
    applied = p;
}

void DistraxEngine::updateRuntimeCoeffs()
{
    const auto& spec = profileSpec(p.profile);
    const float scale = spec.envScale;
    relSlow = timeToCoeff(std::max(0.08f, p.deReverbRelease) / scale, sr);
    gainSmooth = timeToCoeff(std::max(0.02f, p.deNoiseRelease), sr);
    peakDecay = timeToCoeff(std::max(0.45f, p.deReverbRelease * 2.2f), sr);
}

void DistraxEngine::updateFilters()
{
    const auto& spec = profileSpec(p.profile);
    const float nyquist = static_cast<float>(sr * 0.45);
    const float hpf = clamp(p.hpfHz > 1.0f ? p.hpfHz : spec.hpfHz, 20.0f, 250.0f);
    const float x1 = clamp(spec.xover1, 40.0f, nyquist * 0.4f);
    const float x2 = clamp(spec.xover2, x1 + 40.0f, nyquist * 0.6f);
    const float x3 = clamp(spec.xover3, x2 + 80.0f, nyquist * 0.85f);
    const float scale = spec.envScale;

    atkFast = timeToCoeff(0.0012f / scale, sr);
    relFast = timeToCoeff(0.028f / scale, sr);
    atkSlow = timeToCoeff(0.035f / scale, sr);
    relSlow = timeToCoeff(std::max(0.08f, p.deReverbRelease) / scale, sr);
    atkTrans = timeToCoeff(0.0008f / scale, sr);
    relTrans = timeToCoeff(0.045f / scale, sr);
    atkSus = timeToCoeff(0.020f / scale, sr);
    relSus = timeToCoeff(0.180f / scale, sr);
    gainSmooth = timeToCoeff(std::max(0.02f, p.deNoiseRelease), sr);
    gainOpen = timeToCoeff(0.006f, sr);
    reverbOpen = timeToCoeff(0.004f, sr);
    peakDecay = timeToCoeff(std::max(0.45f, p.deReverbRelease * 2.2f), sr);
    paramSmooth = timeToCoeff(0.012f, sr);
    corrAtk = timeToCoeff(0.012f, sr);
    corrRel = timeToCoeff(0.080f, sr);
    corrMix = timeToCoeff(0.040f, sr);
    widthCoeff = timeToCoeff(0.020f, sr);
    monoCoeff = timeToCoeff(0.050f, sr);

    const float mudAmt = spec.lowEndEnhance ? 0.0f : (-1.2f - 3.4f * p.lowEnd);
    const float boostDb = spec.lowEndEnhance ? (1.4f + 4.2f * p.lowEnd) : 0.0f;
    const float cutDb = spec.lowEndEnhance ? (-0.8f - 2.6f * p.lowEnd) : 0.0f;
    const float airDb = 0.6f + 3.8f * p.enhanceAmount;
    const float harshCut = -0.4f - 2.2f * p.enhanceAmount;

    for (int c = 0; c < kMaxCh; ++c)
    {
        auto& s = ch[c];
        s.hpf.setHighpass(sr, hpf, 0.70710678f);
        s.lp1.setLowpass(sr, x1);
        s.hp1.setHighpass(sr, x1);
        s.lp2.setLowpass(sr, x2);
        s.hp2.setHighpass(sr, x2);
        s.lp3.setLowpass(sr, x3);
        s.hp3.setHighpass(sr, x3);
        s.mud.setPeak(sr, spec.mudHz, 0.85f, mudAmt);
        s.pultecBoost.setLowShelf(sr, spec.pultecBoostHz, boostDb);
        s.pultecCut.setPeak(sr, spec.pultecCutHz, 0.9f, cutDb);
        s.deHarsh.setPeak(sr, spec.deessHz * 0.72f, 1.1f, harshCut);
        s.airShelf.setHighShelf(sr, spec.airHz, airDb);
        s.deEssBand.setBandpass(sr, spec.deessHz, 1.05f);
        s.exciteHp.setHighpass(sr, std::min(spec.airHz * 0.45f, 4500.0f), 0.70710678f);
        s.monoLp.setLowpass(sr, clamp(p.monoMakerHz, 40.0f, 400.0f), 0.70710678f);
    }

    analyzeProbe.lp1.setLowpass(sr, x1);
    analyzeProbe.hp1.setHighpass(sr, x1);
    analyzeProbe.lp2.setLowpass(sr, x2);
    analyzeProbe.hp2.setHighpass(sr, x2);
    analyzeProbe.lp3.setLowpass(sr, x3);
    analyzeProbe.hp3.setHighpass(sr, x3);

    sideMonoLp.setLowpass(sr, clamp(p.monoMakerHz, 40.0f, 400.0f), 0.70710678f);
    filtersDirty = false;
}

void DistraxEngine::splitBands(ChannelState& s, float x, float bands[kBands]) noexcept
{
    // Complementary split: each high band is the residual after the lowpass,
    // so the four bands sum back to the input sample-for-sample.
    const float low = s.lp1.process(x);
    const float rest1 = x - low;
    const float lowMid = s.lp2.process(rest1);
    const float rest2 = rest1 - lowMid;
    const float hiMid = s.lp3.process(rest2);
    const float high = rest2 - hiMid;
    bands[0] = low;
    bands[1] = lowMid;
    bands[2] = hiMid;
    bands[3] = high;
}

float DistraxEngine::processChannel(int chIndex, float x, float /*dry*/, float* listenOut) noexcept
{
    auto& s = ch[chIndex];
    const auto& spec = profileSpec(p.profile);
    const auto listen = static_cast<ListenTarget>(p.listen);
    float listenSample = 0.0f;

    float y = x;
    if (p.inputOn)
    {
        const float afterHpf = s.hpf.process(y);
        if (listen == ListenTarget::Input)
            listenSample = y - afterHpf;
        y = afterHpf;
    }

    float bands[kBands] {};
    const bool useMultiband = p.deNoiseOn || p.deReverbOn;
    if (useMultiband)
        splitBands(s, y, bands);

    float denoised[kBands];
    float noiseDelta = 0.0f;

    if (p.deNoiseOn)
    {
        const float floorLin = dbToGain(p.deNoiseFloorDb);
        const float amount = clamp(deNoiseAmtSm.z, 0.0f, 1.0f);
        for (int b = 0; b < kBands; ++b)
        {
            const float env = s.bandEnv[b].process(bands[b], atkFast, relFast);
            float& floor = s.noiseFloor[b];
            if (env < floor)
                floor += 0.04f * (env - floor);
            else
                floor += 0.00010f * (env - floor);
            floor = std::max(floor, 1.0e-6f);

            const float learned = floorLin * (0.55f + 0.10f * static_cast<float>(b));
            const float thresh = std::max(floor * (1.35f + 1.6f * amount), learned * (0.85f + 0.55f * amount));
            float targetG = 1.0f;
            if (env < thresh)
            {
                const float ratio = 1.0f + 2.8f * amount;
                const float r = std::max(env / std::max(thresh, 1.0e-8f), 1.0e-6f);
                targetG = std::pow(r, ratio - 1.0f);
                targetG = clamp(targetG, 1.0f - 0.72f * amount, 1.0f);
            }

            const float dnCoeff = targetG > s.deNoiseGain[b] ? gainOpen : gainSmooth;
            s.deNoiseGain[b] += dnCoeff * (targetG - s.deNoiseGain[b]);
            const float wet = bands[b] * s.deNoiseGain[b];
            denoised[b] = bands[b] + p.deNoiseMix * (wet - bands[b]);
            noiseDelta += bands[b] - wet;
        }
        if (listen == ListenTarget::DeNoise)
            listenSample = noiseDelta;
    }
    else if (useMultiband)
    {
        for (int b = 0; b < kBands; ++b)
            denoised[b] = bands[b];
    }

    float derev[kBands];
    float reverbDelta = 0.0f;
    if (p.deReverbOn)
    {
        const float amount = clamp(deReverbAmtSm.z, 0.0f, 1.0f);
        for (int b = 0; b < kBands; ++b)
        {
            const float fast = s.fastEnv[b].process(denoised[b], atkFast, relFast);
            const float slow = s.slowEnv[b].process(denoised[b], atkSlow, relSlow);
            float& peak = s.reverbPeak[b];
            if (fast > peak)
                peak = fast;
            else
                peak += peakDecay * (0.0f - peak);
            peak = std::max(peak, 1.0e-6f);

            float targetG = 1.0f;
            const bool strongAttack = fast > peak * 0.92f && fast > slow * 1.04f;
            const bool rising = strongAttack || fast > slow * 1.12f;
            const float below = clamp(1.0f - fast / peak, 0.0f, 1.0f);
            const bool tailNow = ! rising && below > 0.20f && peak > 2.5e-5f;
            if (tailNow)
                s.reverbHold[b] = static_cast<int>(0.070 * sr);
            else if (s.reverbHold[b] > 0 && ! strongAttack && fast <= slow * 1.02f)
                --s.reverbHold[b];
            else
                s.reverbHold[b] = 0;

            if ((tailNow || s.reverbHold[b] > 0) && ! strongAttack && fast <= slow * 1.02f && peak > 2.5e-5f)
            {
                const float decay = slow > 1.0e-6f ? clamp((slow - fast) / slow, 0.0f, 1.0f) : 0.0f;
                const float heldBelow = std::max(below, 0.18f);
                const float tailness = clamp(0.68f * heldBelow + 0.36f * decay, 0.0f, 1.0f);
                const float bandBias = (b == 0 ? 0.50f : (b == 3 ? 1.05f : 1.0f));
                targetG = 1.0f - amount * (0.36f + 0.40f * tailness) * bandBias;
                targetG = clamp(targetG, 1.0f - 0.72f * amount, 1.0f);
            }
            const float closeC = timeToCoeff(0.045f, sr);
            const float drCoeff = targetG > s.deReverbGain[b] ? reverbOpen : closeC;
            s.deReverbGain[b] += drCoeff * (targetG - s.deReverbGain[b]);
            const float wet = denoised[b] * s.deReverbGain[b];
            derev[b] = denoised[b] + p.deReverbMix * (wet - denoised[b]);
            reverbDelta += denoised[b] - wet;
        }
        if (listen == ListenTarget::DeReverb)
            listenSample = reverbDelta;
    }
    else if (useMultiband)
    {
        for (int b = 0; b < kBands; ++b)
            derev[b] = denoised[b];
    }

    if (useMultiband)
    {
        y = derev[0] + derev[1] + derev[2] + derev[3];
    }

    float transDelta = 0.0f;
    if (p.transientOn)
    {
        const float fast = s.transFast.process(y, atkTrans, relTrans);
        const float slow = s.transSlow.process(y, atkSus, relSus);
        float boost = 1.0f;
        if (fast > slow * 1.12f && slow > 1.0e-6f)
        {
            const float ratio = clamp(fast / slow, 1.0f, 6.0f);
            boost = 1.0f + transAmtSm.z * 0.85f * (ratio - 1.0f);
            boost = clamp(boost, 1.0f, 1.0f + 1.8f * transAmtSm.z);
        }
        const float wet = y * boost;
        transDelta = wet - y;
        y = y + p.transientMix * transDelta;
        if (listen == ListenTarget::Transient)
            listenSample = transDelta;
    }

    const float preEnhance = y;
    if (p.enhanceOn)
    {
        const float harsh = s.deHarsh.process(y);
        const float harshEnv = s.deHarshEnv.process(harsh, atkFast, relFast);
        const float enhanceAmt = clamp(enhanceAmtSm.z, 0.0f, 1.0f);
        const float harshAmt = clamp((harshEnv - 0.04f) * 6.0f, 0.0f, 1.0f) * enhanceAmt;
        y = y + harshAmt * (harsh - y);

        if (p.deEssOn)
        {
            const float sib = s.deEssBand.process(y);
            const float sibEnv = s.deEssEnv.process(sib, atkFast, relFast);
            const float fullEnv = s.deEssFullEnv.process(y, atkFast, relFast);
            const float ratio = sibEnv / (fullEnv + 1.0e-5f);
            const float absThr = 0.0022f + 0.0065f * (1.0f - p.deEssThreshold);
            const float relThr = 0.16f + 0.20f * (1.0f - p.deEssThreshold);
            if (sibEnv > absThr && ratio > relThr && fullEnv > 1.0e-4f)
            {
                const float excess = clamp((ratio - relThr) / (ratio + 0.08f), 0.0f, 1.0f);
                const float red = clamp(excess * (0.55f + 0.40f * p.deEssThreshold), 0.0f, 0.88f);
                y -= sib * red;
            }
        }

        const float hf = s.exciteHp.process(y);
        const float even = evenHarmonic(hf);
        const float airFollow = s.airEnv.process(y, atkFast, relFast);
        const float airAmt = clamp(airFollow * 3.0f, 0.0f, 1.0f);
        float excited = y + enhanceAmt * (0.22f * even + 0.10f * hf);
        excited = s.airShelf.process(excited);
        y = y + airAmt * (excited - y);

        if (spec.lowEndEnhance)
        {
            y = s.pultecBoost.process(y);
            y = s.pultecCut.process(y);
        }
        else
        {
            y = s.mud.process(y);
        }

        const float drive = clamp(driveSm.z, 0.0f, 1.0f);
        if (p.soundMode == static_cast<int>(SoundMode::Heat))
        {
            const float g = 1.0f + 3.4f * drive + 0.35f;
            float d = y * g;
            const float asym = d + 0.12f * d * std::abs(d);
            float sat = asym / (1.0f + std::abs(asym));
            sat += 0.10f * evenHarmonic(d);
            sat = std::tanh(sat * 1.15f);
            sat = s.heatLp.processLP(sat, 0.35f);
            const float makeup = 1.0f / (1.0f + 0.55f * drive);
            y = y + (0.35f + 0.65f * drive) * (sat * makeup - y);
        }
        else
        {
            const float g = 1.0f + 0.55f * drive;
            const float sat = std::tanh(y * g) / std::max(g * 0.92f, 0.2f);
            y = y + (0.08f + 0.22f * drive) * (sat - y);
        }

        y = preEnhance + p.enhanceMix * (y - preEnhance);
        y = s.dcBlock.process(y);
        if (listen == ListenTarget::Enhance)
            listenSample = y - preEnhance;
    }

    if (listenOut != nullptr)
        *listenOut = listenSample;

    return sanitize(y);
}

void DistraxEngine::applyStereo(float& l, float& r, float dryL, float dryR) noexcept
{
    const float mid = 0.5f * (l + r);
    float side = 0.5f * (l - r);

    const float absL = std::abs(l);
    const float absR = std::abs(r);
    corrL2 += corrMix * (l * l - corrL2);
    corrR2 += corrMix * (r * r - corrR2);
    corrLR += corrMix * (l * r - corrLR);
    const float denom = std::sqrt(std::max(corrL2 * corrR2, 1.0e-16f));
    const float instCorr = denom > 1.0e-8f ? clamp(corrLR / denom, -1.0f, 1.0f) : 1.0f;
    corrSmooth += corrMix * (instCorr - corrSmooth);

    const float diff = std::abs(absL - absR);
    const float sum = absL + absR + 1.0e-6f;
    const float monoScore = 1.0f - clamp(diff / sum * 4.0f + std::abs(side) * 8.0f, 0.0f, 1.0f);
    monoDetect += monoCoeff * (monoScore - monoDetect);
    detectedMono.store(monoDetect > 0.92f && corrSmooth > 0.97f, std::memory_order_relaxed);

    float monoTarget = 0.0f;
    if (p.channelMode == static_cast<int>(ChannelMode::Mono))
        monoTarget = 1.0f;
    else if (p.channelMode == static_cast<int>(ChannelMode::Auto) && detectedMono.load(std::memory_order_relaxed))
        monoTarget = 1.0f;
    monoBlend += monoCoeff * (monoTarget - monoBlend);

    if (monoBlend > 0.0005f)
    {
        l = l + monoBlend * (mid - l);
        r = r + monoBlend * (mid - r);
        if (monoBlend > 0.995f)
        {
            corrMeter.store(1.0f, std::memory_order_relaxed);
            return;
        }
    }

    if (! p.stereoOn)
    {
        corrMeter.store(corrSmooth, std::memory_order_relaxed);
        return;
    }

    const float width = clamp(widthSm.z, 0.0f, 1.0f) * 2.0f;
    widthSmooth += widthCoeff * (width - widthSmooth);
    side *= widthSmooth;

    if (corrSmooth < 0.20f)
    {
        const float danger = clamp((0.20f - corrSmooth) / 1.20f, 0.0f, 1.0f) * p.phaseFix;
        side *= (1.0f - 0.88f * danger);
        const float sideLow = sideMonoLp.process(side);
        side -= sideLow * danger;
        if (corrSmooth < -0.15f && std::abs(mid) < std::abs(side) * 1.4f)
        {
            const float fold = clamp((-corrSmooth - 0.15f) / 0.85f, 0.0f, 1.0f) * p.phaseFix;
            side *= (1.0f - 0.75f * fold);
        }
    }

    float wetL = mid + side;
    float wetR = mid - side;
    if (corrSmooth < -0.35f)
    {
        const float fold = clamp((-corrSmooth - 0.35f) / 0.65f, 0.0f, 1.0f) * p.phaseFix;
        const float monoSafe = (std::abs(dryL) >= std::abs(dryR)) ? dryL : dryR;
        wetL += fold * (monoSafe - wetL);
        wetR += fold * (monoSafe - wetR);
    }
    l = dryL + p.stereoMix * (wetL - dryL);
    r = dryR + p.stereoMix * (wetR - dryR);

    if (static_cast<ListenTarget>(p.listen) == ListenTarget::Stereo)
    {
        l = wetL - dryL;
        r = wetR - dryR;
    }

    corrMeter.store(corrSmooth, std::memory_order_relaxed);
}

void DistraxEngine::startAnalyze()
{
    analyzeRequest.store(true, std::memory_order_release);
    analyzeProgress.store(0.0f, std::memory_order_relaxed);
}

void DistraxEngine::beginAnalyzeOnAudioThread()
{
    analyzeCount = 0;
    sumSq = 0.0;
    peakAbs = 0.0;
    tailSum = 0.0;
    bodySum = 0.0;
    corrAcc = 0.0;
    corrN = 0;
    prevAbs = 0.0f;
    for (int b = 0; b < kBands; ++b)
    {
        bandMin[b] = 1.0;
        bandSum[b] = 0.0;
        analyzeEnv[b] = 0.0f;
    }
    analyzeFullEnv = 0.0f;
    analyzeQuietCount = 0;
    analyzeQuietHop = 0;
    analyzeSlow = 0.0f;
    analyzeFast = 0.0f;
    analyzeProbe.lp1.reset(); analyzeProbe.hp1.reset();
    analyzeProbe.lp2.reset(); analyzeProbe.hp2.reset();
    analyzeProbe.lp3.reset(); analyzeProbe.hp3.reset();
    resultReady.store(false, std::memory_order_relaxed);
    analyzeProgress.store(0.0f, std::memory_order_relaxed);
    analyzing.store(true, std::memory_order_release);
}

void DistraxEngine::accumulateAnalyze(float l, float r, const float bands[kBands]) noexcept
{
    const float m = 0.5f * (l + r);
    const float a = std::abs(m);
    sumSq += static_cast<double>(m * m);
    peakAbs = std::max(peakAbs, static_cast<double>(a));

    const float envC = timeToCoeff(0.020f, sr);
    for (int b = 0; b < kBands; ++b)
    {
        const float e = std::abs(bands[b]);
        analyzeEnv[b] += envC * (e - analyzeEnv[b]);
        bandSum[b] += static_cast<double>(analyzeEnv[b]);
        if (analyzeCount > static_cast<int>(0.05 * sr) && analyzeEnv[b] < bandMin[b] && analyzeEnv[b] > 1.0e-7f)
            bandMin[b] = analyzeEnv[b];
    }

    analyzeFullEnv += envC * (a - analyzeFullEnv);
    if (++analyzeQuietHop >= std::max(1, static_cast<int>(0.010 * sr)))
    {
        analyzeQuietHop = 0;
        if (analyzeQuietCount < 256)
            analyzeQuiet[analyzeQuietCount++] = analyzeFullEnv;
    }

    analyzeFast += timeToCoeff(0.008f, sr) * (a - analyzeFast);
    analyzeSlow += timeToCoeff(0.120f, sr) * (a - analyzeSlow);
    if (analyzeSlow > analyzeFast * 1.08f && analyzeSlow > 1.0e-5f)
        tailSum += static_cast<double>(analyzeSlow - analyzeFast);
    else
        bodySum += static_cast<double>(analyzeFast);
    prevAbs = a;

    const float prod = l * r;
    corrAcc += static_cast<double>(prod >= 0.0f ? 1.0 : -1.0) * static_cast<double>(std::min(std::abs(l), std::abs(r)));
    ++corrN;

    ++analyzeCount;
    const float prog = analyzeTarget > 0 ? static_cast<float>(analyzeCount) / static_cast<float>(analyzeTarget) : 1.0f;
    analyzeProgress.store(clamp(prog, 0.0f, 1.0f), std::memory_order_relaxed);

    if (analyzeCount >= analyzeTarget)
        finishAnalyze();
}

void DistraxEngine::finishAnalyze()
{
    const float n = static_cast<float>(std::max(analyzeCount, 1));
    const float rms = std::sqrt(static_cast<float>(sumSq / static_cast<double>(n)));
    const float peak = static_cast<float>(peakAbs);
    const float crest = rms > 1.0e-6f ? peak / rms : 4.0f;
    const float tail = static_cast<float>(tailSum / std::max(tailSum + bodySum, 1.0e-9));
    const float corr = corrN > 0 ? static_cast<float>(corrAcc / static_cast<double>(corrN)) : 1.0f;

    AnalyzeResult r;
    const float targetRms = dbToGain(-18.0f);
    if (rms < dbToGain(-60.0f))
        r.inputGainDb = 0.0f;
    else
        r.inputGainDb = clamp(gainToDb(targetRms / std::max(rms, 1.0e-5f)), -12.0f, 12.0f);
    if (peak > 1.0e-4f)
    {
        const float peakLimited = gainToDb(dbToGain(-0.6f) / peak);
        r.inputGainDb = std::min(r.inputGainDb, peakLimited);
        r.inputGainDb = clamp(r.inputGainDb, -12.0f, 12.0f);
    }

    float quiet = 1.0e-3f;
    if (analyzeQuietCount > 4)
    {
        float sorted[256];
        for (int i = 0; i < analyzeQuietCount; ++i)
            sorted[i] = analyzeQuiet[i];
        std::sort(sorted, sorted + analyzeQuietCount);
        const int idx = std::max(0, analyzeQuietCount / 8);
        quiet = std::max(sorted[idx], 1.0e-5f);
    }
    const float floorDb = clamp(gainToDb(quiet) - 2.0f, -68.0f, -30.0f);
    float floorAvg = 0.0f;
    for (int b = 0; b < kBands; ++b)
    {
        r.bandFloorDb[b] = clamp(floorDb + 1.5f * static_cast<float>(b), -72.0f, -28.0f);
        floorAvg += r.bandFloorDb[b];
    }
    floorAvg *= 0.25f;
    r.deNoiseFloorDb = floorAvg;
    // Louder measured floors mean more hiss, so they should ask for more de-noise.
    r.deNoiseAmount = clamp(0.16f + (floorAvg + 64.0f) / 64.0f, 0.14f, 0.46f);
    const float wash = quiet / std::max(rms, 1.0e-5f);
    r.deReverbAmount = clamp(0.16f + tail * 0.55f + wash * 1.8f, 0.14f, 0.72f);
    r.transientAmount = clamp(0.55f - (crest - 3.0f) * 0.06f, 0.16f, 0.72f);
    const float highShare = static_cast<float>(bandSum[3] / std::max(bandSum[0] + bandSum[1] + bandSum[2] + bandSum[3], 1.0e-9));
    r.enhanceAmount = clamp(0.28f + (0.22f - highShare) * 1.1f, 0.16f, 0.62f);
    r.crest = crest;
    r.tail = tail;
    r.correlation = corr;

    pendingResult = r;
    lastResult = r;
    analyzing.store(false, std::memory_order_release);
    analyzeProgress.store(1.0f, std::memory_order_relaxed);
    resultReady.store(true, std::memory_order_release);

    for (int c = 0; c < kMaxCh; ++c)
        for (int b = 0; b < kBands; ++b)
            ch[c].noiseFloor[b] = dbToGain(r.bandFloorDb[b]);
}

bool DistraxEngine::consumeAnalyzeResult(AnalyzeResult& out)
{
    if (! resultReady.load(std::memory_order_acquire))
        return false;
    out = pendingResult;
    resultReady.store(false, std::memory_order_release);
    analyzeProgress.store(0.0f, std::memory_order_relaxed);
    return true;
}

void DistraxEngine::process(float* const* channels, int numChannels, int numSamples)
{
    if (channels == nullptr || numChannels <= 0 || numSamples <= 0)
        return;

    if (filtersDirty)
        updateFilters();
    else
        updateRuntimeCoeffs();

    if (analyzeRequest.exchange(false, std::memory_order_acq_rel))
        beginAnalyzeOnAudioThread();

    const int nCh = std::min(numChannels, 2);
    float* left = channels[0];
    float* right = nCh > 1 ? channels[1] : channels[0];
    if (left == nullptr)
        return;
    if (right == nullptr)
        right = left;

    const float inTarget = p.inputOn ? dbToGain(p.inputGainDb) : 1.0f;
    const float outTarget = dbToGain(p.outputGainDb);
    const auto listen = static_cast<ListenTarget>(p.listen);
    float grAcc = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        const float inG = inGainSm.process(inTarget, paramSmooth);
        const float outG = outGainSm.process(outTarget, paramSmooth);
        deNoiseAmtSm.process(p.deNoiseAmount, paramSmooth);
        deReverbAmtSm.process(p.deReverbAmount, paramSmooth);
        transAmtSm.process(p.transientAmount, paramSmooth);
        enhanceAmtSm.process(p.enhanceAmount, paramSmooth);
        widthSm.process(p.stereoWidth, paramSmooth);
        driveSm.process(p.drive, paramSmooth);
        const float mix = mixSm.process(clamp(p.globalMix, 0.0f, 1.0f), paramSmooth);

        const float dryL = sanitize(left[i]);
        const float dryR = sanitize(right[i]);
        float l = dryL * inG;
        float r = dryR * inG;

        float bandsL[kBands] {};
        if (analyzing.load(std::memory_order_relaxed))
        {
            splitBands(analyzeProbe, l, bandsL);
            accumulateAnalyze(l, r, bandsL);
        }

        float listenL = 0.0f, listenR = 0.0f;
        l = processChannel(0, l, dryL, &listenL);
        if (nCh > 1)
            r = processChannel(1, r, dryR, &listenR);
        else
            r = l;

        if (nCh > 1)
            applyStereo(l, r, l, r);

        if (listen != ListenTarget::None)
        {
            if (listen == ListenTarget::Stereo && nCh > 1)
            {
                // already replaced in applyStereo
            }
            else
            {
                l = listenL * 2.4f;
                r = (nCh > 1 ? listenR : listenL) * 2.4f;
            }
        }

        float wetL = l * outG;
        float wetR = r * outG;
        wetL = softClip(wetL);
        wetR = softClip(wetR);

        float outL = dryL + mix * (wetL - dryL);
        float outR = dryR + mix * (wetR - dryR);

        if (listen != ListenTarget::None)
        {
            outL = softClip(l * outG);
            outR = softClip(r * outG);
        }

        left[i] = sanitize(outL);
        if (nCh > 1)
            right[i] = sanitize(outR);

        const float vuC = timeToCoeff(0.300f, sr);
        vuZL += vuC * (std::abs(left[i]) - vuZL);
        vuZR += vuC * (std::abs(nCh > 1 ? right[i] : left[i]) - vuZR);

        const float reduction = 1.0f - 0.25f * (ch[0].deNoiseGain[0] + ch[0].deNoiseGain[1] + ch[0].deNoiseGain[2] + ch[0].deNoiseGain[3]);
        grAcc += reduction;
    }

    vuL.store(vuZL, std::memory_order_relaxed);
    vuR.store(vuZR, std::memory_order_relaxed);
    grSmooth += 0.2f * ((grAcc / static_cast<float>(std::max(numSamples, 1))) - grSmooth);
    grMeter.store(clamp(grSmooth, 0.0f, 1.0f), std::memory_order_relaxed);
}

} // namespace distrax
