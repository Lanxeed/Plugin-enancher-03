#pragma once

#include "DspMath.h"

namespace distrax
{

enum class Profile : int
{
    Voice = 0,
    Piano,
    Drums,
    Guitar,
    Bass,
    Keyboards,
    Hammond,
    Other,
    Count
};

enum class SoundMode : int
{
    Pure = 0,
    Heat = 1
};

enum class ChannelMode : int
{
    Auto = 0,
    Mono = 1,
    Stereo = 2
};

enum class ListenTarget : int
{
    None = 0,
    Input,
    DeNoise,
    DeReverb,
    Transient,
    Enhance,
    Stereo
};

struct ProfileSpec
{
    const char* name;
    const char* italian;
    float hpfHz;
    float xover1;
    float xover2;
    float xover3;
    float envScale;
    float deessHz;
    float airHz;
    float mudHz;
    float pultecBoostHz;
    float pultecCutHz;
    bool lowEndEnhance;
    float recInputDb;
    float recDeNoise;
    float recDeReverb;
    float recTransient;
    float recEnhance;
    float recStereo;
    float recLowEnd;
    float recDrive;
    float recDeEss;
};

inline const ProfileSpec& profileSpec(int index) noexcept
{
    static const ProfileSpec kSpecs[8] = {
        { "VOICE",     "Voce",     80.0f, 180.0f,  900.0f, 3800.0f, 1.00f, 6500.0f, 11000.0f, 280.0f, 120.0f, 250.0f, false, 0.0f, 0.42f, 0.38f, 0.36f, 0.40f, 0.50f, 0.45f, 0.18f, 0.55f },
        { "PIANO",     "Piano",    40.0f, 120.0f,  650.0f, 3200.0f, 0.90f, 7200.0f, 12000.0f, 240.0f,  90.0f, 220.0f, false, 0.0f, 0.28f, 0.32f, 0.42f, 0.34f, 0.55f, 0.40f, 0.14f, 0.20f },
        { "DRUMS",     "Batteria", 30.0f, 100.0f,  500.0f, 4200.0f, 1.35f, 8000.0f, 10000.0f, 300.0f,  70.0f, 180.0f, true,  0.0f, 0.22f, 0.28f, 0.62f, 0.30f, 0.58f, 0.62f, 0.22f, 0.10f },
        { "GUITAR",    "Chitarra", 70.0f, 150.0f,  750.0f, 3400.0f, 1.05f, 5500.0f, 10500.0f, 260.0f, 110.0f, 240.0f, false, 0.0f, 0.34f, 0.30f, 0.44f, 0.38f, 0.52f, 0.42f, 0.20f, 0.18f },
        { "BASS",      "Basso",    25.0f,  80.0f,  280.0f, 1400.0f, 0.75f, 4500.0f,  8000.0f, 220.0f,  60.0f, 150.0f, true,  0.0f, 0.30f, 0.22f, 0.40f, 0.28f, 0.35f, 0.68f, 0.24f, 0.08f },
        { "KEYBOARDS", "Synths",   35.0f, 140.0f,  680.0f, 3600.0f, 0.85f, 7000.0f, 11500.0f, 250.0f,  80.0f, 200.0f, true,  0.0f, 0.26f, 0.34f, 0.30f, 0.36f, 0.60f, 0.50f, 0.16f, 0.12f },
        { "HAMMOND",   "Organi",   40.0f, 130.0f,  620.0f, 2900.0f, 0.70f, 6000.0f,  9500.0f, 230.0f,  75.0f, 190.0f, true,  0.0f, 0.24f, 0.26f, 0.22f, 0.42f, 0.48f, 0.55f, 0.28f, 0.10f },
        { "OTHER",     "Altro",    50.0f, 160.0f,  780.0f, 3500.0f, 0.95f, 6800.0f, 10800.0f, 270.0f, 100.0f, 230.0f, false, 0.0f, 0.32f, 0.36f, 0.34f, 0.32f, 0.54f, 0.38f, 0.15f, 0.16f }
    };

    const int i = index < 0 ? 0 : (index > 7 ? 7 : index);
    return kSpecs[i];
}

struct EngineParams
{
    int profile = 0;
    int soundMode = 0;
    int channelMode = 0;

    bool inputOn = true;
    float inputGainDb = 0.0f;
    float hpfHz = 80.0f;

    bool deNoiseOn = true;
    float deNoiseAmount = 0.42f;
    float deNoiseMix = 1.0f;
    float deNoiseRelease = 0.12f;
    float deNoiseFloorDb = -58.0f;

    bool deReverbOn = true;
    float deReverbAmount = 0.38f;
    float deReverbMix = 1.0f;
    float deReverbRelease = 0.28f;

    bool transientOn = true;
    float transientAmount = 0.36f;
    float transientMix = 1.0f;

    bool enhanceOn = true;
    float enhanceAmount = 0.40f;
    float enhanceMix = 1.0f;
    float drive = 0.18f;
    float lowEnd = 0.45f;
    bool deEssOn = true;
    float deEssThreshold = 0.55f;

    bool stereoOn = true;
    float stereoWidth = 0.50f;
    float stereoMix = 1.0f;
    float phaseFix = 0.55f;
    float monoMakerHz = 120.0f;

    float outputGainDb = 0.0f;
    float globalMix = 1.0f;

    int listen = 0;
};

struct AnalyzeResult
{
    float inputGainDb = 0.0f;
    float deNoiseAmount = 0.4f;
    float deNoiseFloorDb = -58.0f;
    float deReverbAmount = 0.35f;
    float transientAmount = 0.35f;
    float enhanceAmount = 0.35f;
    float bandFloorDb[4] { -60.0f, -60.0f, -60.0f, -60.0f };
    float crest = 4.0f;
    float tail = 0.2f;
    float correlation = 1.0f;
};

} // namespace distrax
