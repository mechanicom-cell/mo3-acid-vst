#pragma once
#include <algorithm>
#include <cmath>

namespace td3mo::dsp
{
    /**
     * Exact Zero-Delay Feedback (ZDF) 4-Pole Coupled Diode Ladder Filter
     * modeled after the Roland TB-303 / Behringer TD-3-MO (Devil Fish) VCF.
     *
     * Circuit topology:
     *  - Coupled 4-stage RC/diode ladder where the first capacitor (C18) is half
     *    the capacitance of stages 2-4 (w1 = 2 * w), producing the iconic TB-303
     *    ~18 dB/oct transition slope and nasal acid squelch.
     *  - Exact transfer function at linear limit:
     *        H(s) = 1 / (0.5 s^4 + 4.5 s^3 + 12 s^2 + 9.5 s + 1)
     *    with -180 deg phase shift at w = 1.4530 * w0 and k_crit = 22.105.
     *  - Cutoff frequency is calibrated by 1 / 1.4530 so the resonant peak and
     *    self-oscillation pitch track fc accurately (enabling musical 1V/oct
     *    Filter Tracking on the TD-3-MO!).
     *  - Feedback high-pass coupling cap (~55 Hz) prevents DC latching and gives
     *    the authentic 303 bass-thinning under heavy resonance.
     *  - Nonlinear diode saturation (tanh) in the feedback node and ladder stages
     *    produces smooth, musical self-oscillation in High Resonance mode.
     */
    class DiodeLadderFilter
    {
    public:
        void prepare(double sampleRate)
        {
            fs = std::max(8000.0, sampleRate);
            hpCoeff = 1.0 - std::exp(-2.0 * pi * 55.0 / fs);
            reset();
        }

        void reset()
        {
            s1 = s2 = s3 = s4 = 0.0;
            fbHpState = 0.0;
            lastOut = 0.0;
        }

        /**
         * Process one sample at the oversampled rate.
         * @param input     Pre-filter audio signal (VCO + Sub + Overdrive)
         * @param cutoffHz  Target resonant cutoff frequency in Hz
         * @param resonance Normalized resonance 0..1
         * @param highRes   True when Accent Sweep switch is set to HIGH resonance
         */
        inline double process(double input, double cutoffHz, double resonance, bool highRes)
        {
            // Calibrate w0 so the resonant peak sits at cutoffHz (w_res = 1.453 * w0)
            const double maxFreq = fs * 0.42;
            const double fc = std::clamp(cutoffHz, 18.0, maxFreq);
            const double w0Hz = fc / 1.4530;

            const double wd = std::min(pi * w0Hz / fs, 1.42);
            const double g  = std::tan(wd);
            const double g1 = 2.0 * g; // Signature TB-303 half-size first capacitor

            // Exact coupled 4-stage ZDF coefficients (bottom-up elimination)
            const double A4 = g / (1.0 + g);
            const double B4 = s4 / (1.0 + g);

            const double d3 = 1.0 + 2.0 * g - g * A4;
            const double A3 = g / d3;
            const double B3 = (s3 + g * B4) / d3;

            const double d2 = 1.0 + 2.0 * g - g * A3;
            const double A2 = g / d2;
            const double B2 = (s2 + g * B3) / d2;

            const double d1 = 1.0 + 2.0 * g1 - g1 * A2;
            const double A1 = g1 / d1;
            const double B1 = (s1 + g1 * B2) / d1;

            const double gamma = A4 * A3 * A2 * A1;
            const double S_out = B4 + A4 * (B3 + A3 * (B2 + A2 * B1));

            // Resonance feedback gain k (critical self-oscillation is k = 22.105)
            // Normal mode goes right up to the edge of screaming squelch (~20.8);
            // High Res mode pushes solidly into self-oscillation (~26.5).
            const double r = std::clamp(resonance, 0.0, 1.0);
            const double rCurve = r * (0.35 + 0.65 * r);
            const double maxK = highRes ? 26.8 : 20.8;
            const double k = rCurve * maxK;

            // High-pass filtered feedback estimate (models 303 feedback coupling cap)
            const double fbEst = S_out - fbHpState;

            // Zero-delay feedback solution with soft diode saturation
            const double uLin = (input - k * fbEst) / (1.0 + k * gamma);
            // Slight asymmetric diode saturation at the ladder input
            const double u = softDiodeClip(uLin);

            // Evaluate ladder stage voltages top-down with subtle per-stage diode softening
            const double y1 = A1 * u + B1;
            const double y2 = A2 * softStage(y1) + B2;
            const double y3 = A3 * softStage(y2) + B3;
            const double y4 = A4 * softStage(y3) + B4;

            // Update trapezoidal integrator states (exact TPT rule: s_new = 2*y - s)
            s1 = std::clamp(2.0 * y1 - s1, -8.0, 8.0);
            s2 = std::clamp(2.0 * y2 - s2, -8.0, 8.0);
            s3 = std::clamp(2.0 * y3 - s3, -8.0, 8.0);
            s4 = std::clamp(2.0 * y4 - s4, -8.0, 8.0);

            // Update feedback coupling HPF state
            fbHpState += hpCoeff * (y4 - fbHpState);

            // Authentic 303/TD-3-MO post-ladder VCA preamp gain makeup:
            // Diode ladder passband drops by 1/(1+k) as resonance rises; compensating
            // partially keeps the unmistakable 303 bass character while hitting punchy
            // studio levels (-10 to -6 dBFS) across the full resonance sweep.
            const double makeup = 1.0 + 0.36 * k;
            lastOut = std::tanh(y4 * makeup * 1.45);
            return lastOut;
        }

        double getLastOutput() const { return lastOut; }

    private:
        static constexpr double pi = 3.14159265358979323846;

        static inline double softDiodeClip(double x)
        {
            // Slightly asymmetric diode ladder entrance saturation
            const double biased = x + 0.03 * x * x;
            constexpr double scale = 0.72;
            return std::tanh(biased * scale) / scale;
        }

        static inline double softStage(double x)
        {
            constexpr double scale = 0.28;
            return std::tanh(x * scale) / scale;
        }

        double fs = 176400.0;
        double hpCoeff = 0.002;
        double s1 = 0.0, s2 = 0.0, s3 = 0.0, s4 = 0.0;
        double fbHpState = 0.0;
        double lastOut = 0.0;
    };
}
