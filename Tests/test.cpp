#include "../Source/Widener.h"
#include <cstdio>
#include <cstdlib>
int main()
{
    const double sr = 48000;
    const char* names[] = { "40 Hz", "60 Hz", "220 Hz", "1 kHz", "bajo+armonicos", "ruido", "golpes" };
    for (int k = 0; k < 7; ++k)
    {
        Widener w; w.width = 1.0f; w.prepare (sr);
        std::vector<float> in;
        for (int i = 0; i < (int) (6 * sr); ++i)
        {
            const double t = i / sr, pi2 = 6.283185307, noise = std::rand() / (double) RAND_MAX - 0.5;
            double v = k == 0 ? std::sin (pi2 * 40 * t) : k == 1 ? std::sin (pi2 * 60 * t)
                     : k == 2 ? std::sin (pi2 * 220 * t) : k == 3 ? std::sin (pi2 * 1000 * t)
                     : k == 4 ? std::sin (pi2 * 55 * t) + .5 * std::sin (pi2 * 110 * t) + .3 * std::sin (pi2 * 440 * t)
                     : k == 5 ? noise : noise * std::exp (-std::fmod (t, 0.5) * 30);
            in.push_back ((float) (0.3 * v));
        }
        auto l = in, r = in;
        w.process (l.data(), r.data(), (int) in.size());
        double em = 0, eo = 0, es = 0, minC = 1;
        for (size_t p = (size_t) sr; p + 2400 <= in.size(); p += 2400)
        {
            double xy = 0, xx = 0, yy = 0;
            for (size_t i = p; i < p + 2400; ++i)
            {
                xy += l[i] * r[i]; xx += l[i] * l[i]; yy += r[i] * r[i];
                const double mono = 0.5 * (l[i] + r[i]), side = 0.5 * (l[i] - r[i]);
                em += mono * mono; es += side * side; eo += in[i] * in[i];
            }
            if (xx * yy > 1e-6) minC = std::min (minC, xy / std::sqrt (xx * yy));
        }
        printf ("%-15s mono %+.2f dB | side %.1f dB | correlacion min %.2f\n", names[k],
                10 * std::log10 (em / eo), 10 * std::log10 (es / eo + 1e-12), minC);
    }
}
