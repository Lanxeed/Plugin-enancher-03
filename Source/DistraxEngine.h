#pragma once

#include "Profiles.h"

#include <array>
#include <atomic>

namespace distrax
{

class DistraxEngine
{
public:
    void prepare(double sampleRate, int maxBlockSize, int numChannels);
    void reset();
    void setParameters(const EngineParams& params);
    void process(float* const* channels, int numChannels, int numSamples);

    void startAnalyze();
    bool isAnalyzing() const noexcept
    {
        return analyzing.load(std::memory_order_relaxed) || analyzeRequest.load(std::memory_order_relaxed);
    }
    float getAnalyzeProgress() const noexcept { return analyzeProgress.load(std::memory_order_relaxed); }
    bool consumeAnalyzeResult(AnalyzeResult& out);

    float getVuLeft() const noexcept { return vuL.load(std::memory_order_relaxed); }
    float getVuRight() const noexcept { return vuR.load(std::memory_order_relaxed); }
    float getGainReduction() const noexcept { return grMeter.load(std::memory_order_relaxed); }
    float getCorrelation() const noexcept { return corrMeter.load(std::memory_order_relaxed); }
    bool isDetectedMono() const noexcept { return detectedMono.load(std::memory_order_relaxed); }
    int getLatencySamples() const noexcept { return 0; }

private:
    static constexpr int kBands = 4;
    static constexpr int kMaxCh = 2;

    struct ChannelState
    {
        Biquad hpf;
        LR4 lp1, hp1, lp2, hp2, lp3, hp3;
        Envelope bandEnv[kBands];
        Envelope fastEnv[kBands];
        Envelope slowEnv[kBands];
        Envelope transFast;
        Envelope transSlow;
        Envelope deHarshEnv;
        Envelope deEssEnv;
        Envelope deEssFullEnv;
        Envelope airEnv;
        float noiseFloor[kBands] { 1.0e-4f, 1.0e-4f, 1.0e-4f, 1.0e-4f };
        float deNoiseGain[kBands] { 1.0f, 1.0f, 1.0f, 1.0f };
        float deReverbGain[kBands] { 1.0f, 1.0f, 1.0f, 1.0f };
        float reverbPeak[kBands] { 0.0f, 0.0f, 0.0f, 0.0f };
        int reverbHold[kBands] { 0, 0, 0, 0 };
        Biquad mud;
        Biquad pultecBoost;
        Biquad pultecCut;
        Biquad deHarsh;
        Biquad airShelf;
        Biquad deEssBand;
        Biquad exciteHp;
        Biquad monoLp;
        OnePole heatLp;
        DcBlock dcBlock;
    };

    void updateFilters();
    void splitBands(ChannelState& ch, float x, float bands[kBands]) noexcept;
    float processChannel(int chIndex, float x, float dry, float* listenOut) noexcept;
    void applyStereo(float& l, float& r, float dryL, float dryR) noexcept;
    void accumulateAnalyze(float l, float r, const float bands[kBands]) noexcept;
    void beginAnalyzeOnAudioThread();
    void finishAnalyze();
    void updateRuntimeCoeffs();

    double sr = 48000.0;
    int maxBlock = 512;
    int channelsPrepared = 2;
    EngineParams p {};
    EngineParams applied {};
    bool filtersDirty = true;

    ChannelState ch[kMaxCh];
    Biquad sideMonoLp;
    float corrL2 = 0.0f, corrR2 = 0.0f, corrLR = 0.0f;
    Envelope corrEnvL, corrEnvR, corrEnvLR;
    float corrSmooth = 1.0f;
    float widthSmooth = 1.0f;
    float vuZL = 0.0f, vuZR = 0.0f;
    float grSmooth = 0.0f;
    float monoDetect = 1.0f;

    float atkFast = 0.2f, relFast = 0.05f;
    float atkSlow = 0.02f, relSlow = 0.004f;
    float atkTrans = 0.35f, relTrans = 0.08f;
    float atkSus = 0.01f, relSus = 0.003f;
    float gainSmooth = 0.05f;
    float gainOpen = 0.2f;
    float reverbOpen = 0.25f;
    float peakDecay = 0.002f;
    float paramSmooth = 0.02f;
    float corrAtk = 0.01f, corrRel = 0.002f;
    float corrMix = 0.002f;
    float widthCoeff = 0.01f;
    float monoCoeff = 0.0015f;

    Smoother inGainSm, outGainSm, mixSm;
    Smoother deNoiseAmtSm, deReverbAmtSm, transAmtSm, enhanceAmtSm, widthSm, driveSm;
    float monoBlend = 0.0f;

    ChannelState analyzeProbe;
    std::atomic<bool> analyzing { false };
    std::atomic<bool> analyzeRequest { false };
    std::atomic<float> analyzeProgress { 0.0f };
    std::atomic<bool> resultReady { false };
    AnalyzeResult pendingResult {};
    AnalyzeResult lastResult {};

    int analyzeTarget = 0;
    int analyzeCount = 0;
    double sumSq = 0.0;
    double peakAbs = 0.0;
    double bandMin[kBands] { 1.0, 1.0, 1.0, 1.0 };
    double bandSum[kBands] { 0.0, 0.0, 0.0, 0.0 };
    float analyzeEnv[kBands] {};
    float analyzeFullEnv = 0.0f;
    float analyzeQuiet[256] {};
    int analyzeQuietCount = 0;
    int analyzeQuietHop = 0;
    float analyzeSlow = 0.0f;
    float analyzeFast = 0.0f;
    double tailSum = 0.0;
    double bodySum = 0.0;
    double corrAcc = 0.0;
    int corrN = 0;
    float prevAbs = 0.0f;

    std::atomic<float> vuL { 0.0f };
    std::atomic<float> vuR { 0.0f };
    std::atomic<float> grMeter { 0.0f };
    std::atomic<float> corrMeter { 1.0f };
    std::atomic<bool> detectedMono { false };
};

} // namespace distrax
