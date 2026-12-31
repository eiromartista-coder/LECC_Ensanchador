// Motor DSP sin JUCE. Salida: L = entrada + S + t,  R = entrada - S + t
#pragma once
#include <vector>
#include <cmath>
#include <algorithm>

struct Widener
{
    static constexpr float monoTrace = 0.10f;  // resto del efecto que queda en mono (0 = centro intacto al 100%)
    float width = 0.5f;                        // 0..1
    bool bypass = false;
    float correlation = 1.0f;

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        buf.assign ((size_t) (0.05 * sr) + 4, 0.0f);
        write = 0; phaseUp = phaseDown = 0.0;
        inHp = sideHp = traceHp = Hp4();
        inHp.set (120.0, sr); sideHp.set (120.0, sr); traceHp.set (120.0, sr);
        amount = envM = envS = xy = xx = yy = 0; guard = 1; correlation = 1;
    }

    void process (float* l, float* r, int n)
    {
        const float aSmooth = coef (0.020), aEnv = coef (0.010), aRel = coef (0.050), aMeter = coef (0.100);
        const double window = 0.0035;                          // barrido de 3.5 ms
        const double up   = (std::pow (2.0,  6.0 / 1200.0) - 1.0) / window / sr;
        const double down = (1.0 - std::pow (2.0, -6.0 / 1200.0)) / window / sr;

        for (int i = 0; i < n; ++i)
        {
            const float inL = l[i], inR = r[i], mid = 0.5f * (inL + inR);
            amount += aSmooth * ((bypass ? 0.0f : width) - amount);

            buf[(size_t) write] = inHp.run (mid);              // los graves no entran al efecto
            phaseDown += down; if (phaseDown >= 1) phaseDown -= 1;
            phaseUp   += up;   if (phaseUp   >= 1) phaseUp   -= 1;
            const float a = shifted (phaseDown,       0.0080);  // -6 cents, 8 a 11.5 ms
            const float b = shifted (1.0 - phaseUp,   0.0115);  // +6 cents, 11.5 a 15 ms
            if (++write >= (int) buf.size()) write = 0;

            float s = sideHp.run (0.7f * (a - b)) * amount;
            const float t = traceHp.run (0.5f * (a + b)) * monoTrace * amount;

            // Guardia de fase: el Side nunca supera al Mid, así la correlación no baja de 0
            const float m = mid + t;
            envM += aEnv * (m * m - envM);
            envS += aEnv * (s * s - envS);
            const float limit = envS > 1.0e-12f ? std::min (1.0f, 0.85f * std::sqrt (envM / envS)) : 1.0f;
            guard = limit < guard ? limit : guard + aRel * (limit - guard);
            s *= guard;

            l[i] = inL + s + t;
            r[i] = inR - s + t;

            xy += aMeter * (l[i] * r[i] - xy);
            xx += aMeter * (l[i] * l[i] - xx);
            yy += aMeter * (r[i] * r[i] - yy);
        }
        const float d = std::sqrt (xx * yy);
        correlation = d > 1.0e-9f ? std::max (-1.0f, std::min (1.0f, xy / d)) : 1.0f;
    }

private:
    struct Biquad
    {
        float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
        float run (float x)
        {
            const float y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }
    };
    struct Hp4      // Linkwitz-Riley 24 dB/oct
    {
        Biquad p, q;
        void set (double f, double fs)
        {
            const double w = 2 * 3.141592653589793 * f / fs, c = std::cos (w), al = std::sin (w) / std::sqrt (2.0);
            p.b0 = p.b2 = (float) ((1 + c) / 2 / (1 + al)); p.b1 = -2 * p.b0;
            p.a1 = (float) (-2 * c / (1 + al)); p.a2 = (float) ((1 - al) / (1 + al));
            q = p;
        }
        float run (float x) { return q.run (p.run (x)); }
    };

    float read (double seconds) const
    {
        double pos = write - seconds * sr;
        if (pos < 0) pos += (double) buf.size();
        const size_t i = (size_t) pos, j = (i + 1) % buf.size();
        const float f = (float) (pos - (double) i);
        return buf[i] + f * (buf[j] - buf[i]);
    }
    // Dos lecturas cruzadas (ganancias que suman 1) para que el barrido no haga clics
    float shifted (double phase, double base) const
    {
        const double p2 = phase < 0.5 ? phase + 0.5 : phase - 0.5;
        const double s = std::sin (3.141592653589793 * phase);
        const float g = (float) (s * s);
        return g * read (base + 0.0035 * phase) + (1 - g) * read (base + 0.0035 * p2);
    }
    float coef (double sec) const { return (float) (1.0 - std::exp (-1.0 / (sec * sr))); }

    double sr = 44100, phaseUp = 0, phaseDown = 0;
    std::vector<float> buf;
    int write = 0;
    Hp4 inHp, sideHp, traceHp;
    float amount = 0, envM = 0, envS = 0, guard = 1, xy = 0, xx = 0, yy = 0;
};
