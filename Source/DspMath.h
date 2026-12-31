#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace distrax
{

inline constexpr float kPi = 3.14159265358979323846f;
inline constexpr float kTiny = 1.0e-20f;

inline float clamp(float x, float lo, float hi) noexcept
{
    return x < lo ? lo : (x > hi ? hi : x);
}

inline float dbToGain(float db) noexcept
{
    return std::pow(10.0f, db * 0.05f);
}

inline float gainToDb(float g) noexcept
{
    return 20.0f * std::log10(std::max(g, 1.0e-12f));
}

inline float sanitize(float x) noexcept
{
    if (! std::isfinite(x))
        return 0.0f;
    return clamp(x, -8.0f, 8.0f);
}

inline float timeToCoeff(float seconds, double sampleRate) noexcept
{
    const float t = std::max(seconds, 1.0e-5f);
    return 1.0f - std::exp(-1.0f / (t * static_cast<float>(sampleRate)));
}

inline float flushDenormal(float x) noexcept
{
    return x + kTiny - kTiny;
}

struct Biquad
{
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    float z1 = 0.0f, z2 = 0.0f;

    void reset() noexcept { z1 = z2 = 0.0f; }

    float process(float x) noexcept
    {
        const float y = b0 * x + z1;
        z1 = flushDenormal(b1 * x - a1 * y + z2);
        z2 = flushDenormal(b2 * x - a2 * y);
        return y;
    }

    void setLowpass(double sr, float freq, float q) noexcept
    {
        setCommon(sr, freq, q, 0);
    }

    void setHighpass(double sr, float freq, float q) noexcept
    {
        setCommon(sr, freq, q, 1);
    }

    void setBandpass(double sr, float freq, float q) noexcept
    {
        setCommon(sr, freq, q, 2);
    }

    void setLowShelf(double sr, float freq, float gainDb) noexcept
    {
        const float f = clamp(freq, 20.0f, static_cast<float>(sr * 0.45));
        const float a = std::pow(10.0f, gainDb / 40.0f);
        const float w0 = 2.0f * kPi * f / static_cast<float>(sr);
        const float cosw = std::cos(w0);
        const float sinw = std::sin(w0);
        const float alpha = sinw / 2.0f * std::sqrt(2.0f);
        const float twoSqrtAAlpha = 2.0f * std::sqrt(a) * alpha;
        const float b0n = a * ((a + 1.0f) - (a - 1.0f) * cosw + twoSqrtAAlpha);
        const float b1n = 2.0f * a * ((a - 1.0f) - (a + 1.0f) * cosw);
        const float b2n = a * ((a + 1.0f) - (a - 1.0f) * cosw - twoSqrtAAlpha);
        const float a0n = (a + 1.0f) + (a - 1.0f) * cosw + twoSqrtAAlpha;
        const float a1n = -2.0f * ((a - 1.0f) + (a + 1.0f) * cosw);
        const float a2n = (a + 1.0f) + (a - 1.0f) * cosw - twoSqrtAAlpha;
        setNorm(b0n, b1n, b2n, a0n, a1n, a2n);
    }

    void setHighShelf(double sr, float freq, float gainDb) noexcept
    {
        const float f = clamp(freq, 20.0f, static_cast<float>(sr * 0.45));
        const float a = std::pow(10.0f, gainDb / 40.0f);
        const float w0 = 2.0f * kPi * f / static_cast<float>(sr);
        const float cosw = std::cos(w0);
        const float sinw = std::sin(w0);
        const float alpha = sinw / 2.0f * std::sqrt(2.0f);
        const float twoSqrtAAlpha = 2.0f * std::sqrt(a) * alpha;
        const float b0n = a * ((a + 1.0f) + (a - 1.0f) * cosw + twoSqrtAAlpha);
        const float b1n = -2.0f * a * ((a - 1.0f) + (a + 1.0f) * cosw);
        const float b2n = a * ((a + 1.0f) + (a - 1.0f) * cosw - twoSqrtAAlpha);
        const float a0n = (a + 1.0f) - (a - 1.0f) * cosw + twoSqrtAAlpha;
        const float a1n = 2.0f * ((a - 1.0f) - (a + 1.0f) * cosw);
        const float a2n = (a + 1.0f) - (a - 1.0f) * cosw - twoSqrtAAlpha;
        setNorm(b0n, b1n, b2n, a0n, a1n, a2n);
    }

    void setPeak(double sr, float freq, float q, float gainDb) noexcept
    {
        const float f = clamp(freq, 20.0f, static_cast<float>(sr * 0.45));
        const float a = std::pow(10.0f, gainDb / 40.0f);
        const float w0 = 2.0f * kPi * f / static_cast<float>(sr);
        const float cosw = std::cos(w0);
        const float sinw = std::sin(w0);
        const float alpha = sinw / (2.0f * std::max(q, 0.05f));
        const float b0n = 1.0f + alpha * a;
        const float b1n = -2.0f * cosw;
        const float b2n = 1.0f - alpha * a;
        const float a0n = 1.0f + alpha / a;
        const float a1n = -2.0f * cosw;
        const float a2n = 1.0f - alpha / a;
        setNorm(b0n, b1n, b2n, a0n, a1n, a2n);
    }

private:
    void setCommon(double sr, float freq, float q, int type) noexcept
    {
        const float f = clamp(freq, 10.0f, static_cast<float>(sr * 0.45));
        const float w0 = 2.0f * kPi * f / static_cast<float>(sr);
        const float cosw = std::cos(w0);
        const float sinw = std::sin(w0);
        const float alpha = sinw / (2.0f * std::max(q, 0.05f));
        float b0n = 1.0f, b1n = 0.0f, b2n = 0.0f;
        const float a0n = 1.0f + alpha;
        const float a1n = -2.0f * cosw;
        const float a2n = 1.0f - alpha;

        if (type == 0)
        {
            b0n = (1.0f - cosw) * 0.5f;
            b1n = 1.0f - cosw;
            b2n = (1.0f - cosw) * 0.5f;
        }
        else if (type == 1)
        {
            b0n = (1.0f + cosw) * 0.5f;
            b1n = -(1.0f + cosw);
            b2n = (1.0f + cosw) * 0.5f;
        }
        else
        {
            b0n = alpha;
            b1n = 0.0f;
            b2n = -alpha;
        }

        setNorm(b0n, b1n, b2n, a0n, a1n, a2n);
    }

    void setNorm(float b0n, float b1n, float b2n, float a0n, float a1n, float a2n) noexcept
    {
        const float inv = 1.0f / a0n;
        b0 = b0n * inv;
        b1 = b1n * inv;
        b2 = b2n * inv;
        a1 = a1n * inv;
        a2 = a2n * inv;
    }
};

struct LR4
{
    Biquad a, b;

    void reset() noexcept
    {
        a.reset();
        b.reset();
    }

    void setLowpass(double sr, float freq) noexcept
    {
        a.setLowpass(sr, freq, 0.70710678f);
        b.setLowpass(sr, freq, 0.70710678f);
    }

    void setHighpass(double sr, float freq) noexcept
    {
        a.setHighpass(sr, freq, 0.70710678f);
        b.setHighpass(sr, freq, 0.70710678f);
    }

    float process(float x) noexcept
    {
        return b.process(a.process(x));
    }
};

struct Envelope
{
    float y = 0.0f;

    void reset() noexcept { y = 0.0f; }

    float process(float x, float atk, float rel) noexcept
    {
        const float target = std::abs(x);
        const float c = target > y ? atk : rel;
        y = flushDenormal(y + c * (target - y));
        return y;
    }
};

struct OnePole
{
    float z = 0.0f;
    float processLP(float x, float c) noexcept
    {
        z = flushDenormal(z + c * (x - z));
        return z;
    }
};

struct DcBlock
{
    float x1 = 0.0f;
    float y1 = 0.0f;

    void reset() noexcept { x1 = y1 = 0.0f; }

    float process(float x) noexcept
    {
        const float y = x - x1 + 0.995f * y1;
        x1 = x;
        y1 = flushDenormal(y);
        return y1;
    }
};

struct Smoother
{
    float z = 0.0f;

    void reset(float v) noexcept { z = v; }

    float process(float target, float c) noexcept
    {
        z = flushDenormal(z + c * (target - z));
        return z;
    }
};

inline float softClip(float x) noexcept
{
    const float a = std::abs(x);
    if (a <= 0.89f)
        return x;
    const float s = x < 0.0f ? -1.0f : 1.0f;
    const float t = (a - 0.89f) / 0.41f;
    return s * (0.89f + 0.11f * std::tanh(t));
}

inline float evenHarmonic(float x) noexcept
{
    return x * std::abs(x);
}

} // namespace distrax
