#pragma once

#include <cmath>
#include <cstdint>
#include <algorithm>

namespace AnalogDSP
{

constexpr double kPi = 3.14159265358979323846;

// ============================================================================
// 64-bit Direct Form II Transposed Biquad Filter
// ============================================================================
struct Biquad64
{
    double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
    double z1 = 0.0, z2 = 0.0;

    void reset() noexcept { z1 = 0.0; z2 = 0.0; }

    void setHighPass (double freqHz, double q, double sr) noexcept
    {
        const double f = std::clamp (freqHz, 10.0, sr * 0.45);
        const double w0 = 2.0 * kPi * f / sr;
        const double c = std::cos (w0);
        const double s = std::sin (w0);
        const double alpha = s / (2.0 * std::max (0.1, q));

        const double a0 = 1.0 + alpha;
        b0 =  ((1.0 + c) * 0.5) / a0;
        b1 = -(1.0 + c) / a0;
        b2 =  ((1.0 + c) * 0.5) / a0;
        a1 = (-2.0 * c) / a0;
        a2 =  (1.0 - alpha) / a0;
    }

    void setLowPass (double freqHz, double q, double sr) noexcept
    {
        const double f = std::clamp (freqHz, 500.0, sr * 0.45);
        const double w0 = 2.0 * kPi * f / sr;
        const double c = std::cos (w0);
        const double s = std::sin (w0);
        const double alpha = s / (2.0 * std::max (0.1, q));

        const double a0 = 1.0 + alpha;
        b0 = ((1.0 - c) * 0.5) / a0;
        b1 =  (1.0 - c) / a0;
        b2 = ((1.0 - c) * 0.5) / a0;
        a1 = (-2.0 * c) / a0;
        a2 =  (1.0 - alpha) / a0;
    }

    void setHighShelf (double freqHz, double gainDb, double sr) noexcept
    {
        const double f = std::clamp (freqHz, 800.0, sr * 0.42);
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w0 = 2.0 * kPi * f / sr;
        const double c = std::cos (w0);
        const double s = std::sin (w0);
        const double alpha = s * 0.5 * std::sqrt (2.0);
        const double twoSqrtAAlpha = 2.0 * std::sqrt (A) * alpha;

        const double a0 = (A + 1.0) - (A - 1.0) * c + twoSqrtAAlpha;
        b0 = (A * ((A + 1.0) + (A - 1.0) * c + twoSqrtAAlpha)) / a0;
        b1 = (-2.0 * A * ((A - 1.0) + (A + 1.0) * c)) / a0;
        b2 = (A * ((A + 1.0) + (A - 1.0) * c - twoSqrtAAlpha)) / a0;
        a1 = (2.0 * ((A - 1.0) - (A + 1.0) * c)) / a0;
        a2 = ((A + 1.0) - (A - 1.0) * c - twoSqrtAAlpha) / a0;
    }

    void setLowShelf (double freqHz, double gainDb, double sr) noexcept
    {
        const double f = std::clamp (freqHz, 20.0, sr * 0.35);
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w0 = 2.0 * kPi * f / sr;
        const double c = std::cos (w0);
        const double s = std::sin (w0);
        const double alpha = s * 0.5 * std::sqrt (2.0);
        const double twoSqrtAAlpha = 2.0 * std::sqrt (A) * alpha;

        const double a0 = (A + 1.0) + (A - 1.0) * c + twoSqrtAAlpha;
        b0 = (A * ((A + 1.0) - (A - 1.0) * c + twoSqrtAAlpha)) / a0;
        b1 = (2.0 * A * ((A - 1.0) - (A + 1.0) * c)) / a0;
        b2 = (A * ((A + 1.0) - (A - 1.0) * c - twoSqrtAAlpha)) / a0;
        a1 = (-2.0 * ((A - 1.0) + (A + 1.0) * c)) / a0;
        a2 = ((A + 1.0) + (A - 1.0) * c - twoSqrtAAlpha) / a0;
    }

    inline double process (double x) noexcept
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
};

// ============================================================================
// 64-bit Precision DC Blocker (~5 Hz)
// ============================================================================
struct DcBlocker64
{
    double x1 = 0.0, y1 = 0.0, r = 0.9996;

    void reset() noexcept { x1 = 0.0; y1 = 0.0; }

    void setSampleRate (double sr) noexcept
    {
        r = std::exp (-2.0 * kPi * 5.0 / sr);
    }

    inline double process (double x) noexcept
    {
        const double y = x - x1 + r * y1;
        x1 = x;
        y1 = y;
        return y;
    }
};

// ============================================================================
// Ultra-Low-Level Analog Hardware Noise, Heater Hum & Thermal Drift Generator
// ============================================================================
struct AnalogFloorGenerator
{
    uint64_t rngState = 0x9E3779B97F4A7C15ULL;
    double humPhase60  = 0.0;
    double humPhase120 = 0.0;
    double driftPhase  = 0.0;
    double inc60  = 0.0;
    double inc120 = 0.0;
    double incDrift = 0.0;
    double pinkB0 = 0.0, pinkB1 = 0.0, pinkB2 = 0.0;

    void prepare (double sr, uint64_t seedOffset) noexcept
    {
        rngState = 0x9E3779B97F4A7C15ULL ^ (seedOffset * 0xBF58476D1CE4E5B9ULL);
        inc60    = 2.0 * kPi * 60.0  / sr;
        inc120   = 2.0 * kPi * 120.0 / sr;
        incDrift = 2.0 * kPi * 0.17  / sr;
    }

    inline double nextWhite() noexcept
    {
        uint64_t z = (rngState += 0x9E3779B97F4A7C15ULL);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        z = z ^ (z >> 31);
        return (static_cast<double> (z >> 11) * (1.0 / 9007199254740992.0)) * 2.0 - 1.0;
    }

    inline double processFloor (double noiseGain, double& outThermalDrift) noexcept
    {
        const double w = nextWhite();
        pinkB0 = 0.99765 * pinkB0 + w * 0.0990460;
        pinkB1 = 0.96300 * pinkB1 + w * 0.2965164;
        pinkB2 = 0.57000 * pinkB2 + w * 1.0526913;
        const double pink = (pinkB0 + pinkB1 + pinkB2 + w * 0.1848) * 0.06;

        humPhase60  += inc60;
        humPhase120 += inc120;
        driftPhase  += incDrift;
        if (humPhase60  > 2.0 * kPi) humPhase60  -= 2.0 * kPi;
        if (humPhase120 > 2.0 * kPi) humPhase120 -= 2.0 * kPi;
        if (driftPhase  > 2.0 * kPi) driftPhase  -= 2.0 * kPi;

        outThermalDrift = std::sin (driftPhase) * 0.015;
        const double hum = std::sin (humPhase60) * 0.18 + std::sin (humPhase120) * 0.35;
        return (pink + hum * 0.15) * noiseGain;
    }
};

// ============================================================================
// Analog Transformer Core with Frequency-Dependent Flux & Magnetic Hysteresis
// ============================================================================
struct TransformerCore
{
    double fluxState = 0.0;
    double prevH     = 0.0;
    double fluxDecay = 0.99;
    double lfLeak    = 0.01;
    Biquad64 headBump;
    Biquad64 hfRolloff;
    DcBlocker64 dc;

    void reset() noexcept
    {
        fluxState = 0.0;
        prevH = 0.0;
        headBump.reset();
        hfRolloff.reset();
        dc.reset();
    }

    void prepare (double sr, double bumpFreqHz, double bumpDb, double rolloffHz) noexcept
    {
        fluxDecay = std::exp (-2.0 * kPi * 52.0 / sr);
        lfLeak    = 1.0 - fluxDecay;
        headBump.setLowShelf (bumpFreqHz, bumpDb, sr);
        hfRolloff.setLowPass (rolloffHz, 0.68, sr);
        dc.setSampleRate (sr);
    }

    inline double process (double x, double ironAmount, double coreDrive, double hystAmount) noexcept
    {
        if (ironAmount <= 1.0e-4)
            return x;

        const double shaped = hfRolloff.process (headBump.process (x));

        const double dH = shaped - prevH;
        prevH = shaped;
        fluxState = fluxDecay * fluxState + lfLeak * shaped;

        const double drive = 1.0 + ironAmount * coreDrive;
        const double hEff  = (shaped + fluxState * 0.72 * ironAmount) * drive + dH * hystAmount;
        const double sat   = std::tanh (hEff) / drive;

        const double s2 = sat * sat;
        const double s3 = s2 * sat;
        const double s5 = s3 * s2;
        const double ironHarm = sat - 0.048 * ironAmount * s3 + 0.014 * ironAmount * s2 + 0.010 * ironAmount * s5;
        const double cleanOut = dc.process (ironHarm);

        return x * (1.0 - ironAmount) + cleanOut * ironAmount;
    }
};

// ============================================================================
// Tube Swap Profiles (6386 Creamy / 6BC8 Mastering Clean / 6BA6 Aggressive)
// ============================================================================
struct TubeProfile
{
    double driveMult;
    double asymMult;
    double kneeMult;
    double gridLimitAmt;
};

inline TubeProfile getTubeProfile (int tubeIdx) noexcept
{
    switch (tubeIdx)
    {
        case 1:  return { 0.78, 0.62, 1.18, 0.10 }; // 6BC8: Clean mastering headroom, silky open highs
        case 2:  return { 1.32, 1.35, 0.82, 0.24 }; // 6BA6: Punchy, richer 3rd/2nd harmonics, firmer grab
        default: return { 1.00, 1.00, 1.00, 0.16 }; // 6386: Classic Fairchild/Sta-Level creamy dual-triode
    }
}

// ============================================================================
// Dual-Triode Push-Pull Remote-Cutoff Vari-Mu Gain Cell + B+ Supply Sag
// ============================================================================
struct VariMuTubeCell
{
    double sagEnv = 0.0;
    double sagAtt = 0.99;
    double sagRel = 0.999;
    double cathodeEnv = 0.0;
    double cathCoeff  = 0.99;
    DcBlocker64 dc;

    void reset() noexcept
    {
        sagEnv = 0.0;
        cathodeEnv = 0.0;
        dc.reset();
    }

    void prepare (double sr) noexcept
    {
        sagAtt    = std::exp (-1.0 / (0.032 * sr));
        sagRel    = std::exp (-1.0 / (0.240 * sr));
        cathCoeff = std::exp (-1.0 / (0.018 * sr));
        dc.setSampleRate (sr);
    }

    inline double process (double x, double grGainLinear, double tubeDrive01,
                           double tubeDriveScale, double tubeBiasAsym,
                           double sagDepth, double thermalDrift,
                           const TubeProfile& tp) noexcept
    {
        const double energy = std::abs (x);
        sagEnv = (energy > sagEnv)
            ? (sagAtt * sagEnv + (1.0 - sagAtt) * energy)
            : (sagRel * sagEnv + (1.0 - sagRel) * energy);

        const double supplyMod = 1.0 / (1.0 + sagEnv * sagDepth);

        cathodeEnv = cathCoeff * cathodeEnv + (1.0 - cathCoeff) * (x * x);
        const double dynamicBias = std::min (0.12, cathodeEnv * 0.06 * tubeDrive01);

        const double compressed = x * grGainLinear * supplyMod;

        const double grStress = std::clamp (1.0 - grGainLinear, 0.0, 0.95);
        const double effDrive = 1.0 + tubeDrive01 * (tubeDriveScale * tp.driveMult - 1.0) + grStress * 0.50 * tubeDrive01;
        const double asym     = (tubeBiasAsym * tp.asymMult + dynamicBias + thermalDrift) * (0.6 + 0.85 * tubeDrive01);

        const double posBranch = std::tanh (( compressed * effDrive) + asym) - std::tanh (asym);
        const double negBranch = std::tanh ((-compressed * effDrive) + asym * 0.70) - std::tanh (asym * 0.70);
        const double pushPull  = 0.5 * (posBranch - negBranch) / std::max (0.5, effDrive);

        const double softGrid = pushPull / (1.0 + tp.gridLimitAmt * tubeDrive01 * std::abs (pushPull));
        const double wetTube  = dc.process (softGrid);

        return compressed * (1.0 - tubeDrive01) + wetTube * tubeDrive01;
    }
};

// ============================================================================
// Output Analog Soft Clipper (Transparently tames stray peaks near -0.3 dBFS)
// ============================================================================
inline double softClipOutput (double x) noexcept
{
    constexpr double ceiling = 0.966; // ~ -0.3 dBFS
    constexpr double knee    = 0.78;
    const double ax = std::abs (x);
    if (ax <= knee)
        return x;

    const double excess = (ax - knee) / (ceiling - knee);
    const double shaped = knee + (ceiling - knee) * std::tanh (excess);
    return (x >= 0.0) ? shaped : -shaped;
}

// ============================================================================
// Program-Dependent Dual-Stage RC Detector (Hybrid Peak + RMS)
// ============================================================================
struct ProgramDependentDetector
{
    double fastEnv = 0.0;
    double slowEnv = 0.0;
    double rmsSq   = 0.0;

    void reset() noexcept
    {
        fastEnv = 0.0;
        slowEnv = 0.0;
        rmsSq   = 0.0;
    }

    inline double process (double scSample, double attCoeff, double fastRelCoeff,
                           double slowRelCoeff, double rmsCoeff, double rmsBlend,
                           bool dualStageAuto) noexcept
    {
        const double rect = std::abs (scSample);
        rmsSq = rmsCoeff * rmsSq + (1.0 - rmsCoeff) * (scSample * scSample);
        const double rmsVal = std::sqrt (std::max (0.0, rmsSq));

        const double detIn = rect * (1.0 - rmsBlend) + rmsVal * rmsBlend;

        if (detIn > fastEnv)
            fastEnv = attCoeff * fastEnv + (1.0 - attCoeff) * detIn;
        else
            fastEnv = fastRelCoeff * fastEnv + (1.0 - fastRelCoeff) * detIn;

        if (! dualStageAuto)
        {
            slowEnv = fastEnv;
            return fastEnv;
        }

        const double slowAtt = std::sqrt (attCoeff);
        if (detIn > slowEnv)
            slowEnv = slowAtt * slowEnv + (1.0 - slowAtt) * detIn;
        else
            slowEnv = slowRelCoeff * slowEnv + (1.0 - slowRelCoeff) * detIn;

        return std::max (fastEnv, slowEnv * 0.88);
    }
};

// ============================================================================
// 5 Classic Hardware Vari-Mu Circuit Profiles
// ============================================================================
struct CircuitProfile
{
    double kneeFactor;
    double tubeDriveScale;
    double tubeBiasAsym;
    double sagDepth;
    double attScale;
    double relScale;
    double slowRelMult;
    double rmsBlend;
    double inBumpFreq;
    double inBumpDb;
    double outBumpFreq;
    double outBumpDb;
    double hfRolloffHz;
    double coreDrive;
    double hystAmount;
    double airFreqHz;
    double crosstalk;
    double lrTolerance;
    double noiseGain;
};

inline CircuitProfile getCircuitProfile (int modelIdx) noexcept
{
    switch (modelIdx)
    {
        case 1: // MAN-MU — Mastering silver-blue Vari-Mu
            return {
                12.0, 1.45, 0.06, 0.06,
                1.15, 1.12, 4.2, 0.42,
                38.0, 0.35, 32.0, 0.25, 29500.0,
                0.78, 0.025, 10800.0, 0.0005, 0.08, 0.000018
            };
        case 2: // U-176 — Punchy variable-bias tube
            return {
                5.5, 2.38, 0.21, 0.16,
                0.68, 0.84, 3.2, 0.22,
                58.0, 0.72, 48.0, 0.55, 21500.0,
                1.48, 0.055, 6800.0, 0.0014, 0.18, 0.000032
            };
        case 3: // AL-436 — British vintage olive-green Vari-Mu
            return {
                4.5, 2.78, 0.27, 0.23,
                0.88, 1.38, 5.2, 0.35,
                68.0, 0.98, 52.0, 0.78, 18500.0,
                1.88, 0.078, 5400.0, 0.0020, 0.24, 0.000042
            };
        case 4: // STA-LVL — Classic broadcast 6386 tube leveler
            return {
                6.2, 2.55, 0.24, 0.26,
                0.82, 1.55, 5.8, 0.50,
                52.0, 0.85, 44.0, 0.65, 20000.0,
                1.65, 0.065, 7200.0, 0.0016, 0.20, 0.000038
            };
        default: // 0: FAIR-670 — Signature pearl-white 670 mastering Vari-Mu
            return {
                7.8, 1.92, 0.14, 0.12,
                1.00, 1.00, 3.8, 0.32,
                46.0, 0.55, 40.0, 0.42, 25500.0,
                1.18, 0.042, 8400.0, 0.0009, 0.12, 0.000024
            };
    }
}

} // namespace AnalogDSP
