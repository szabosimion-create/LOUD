#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

// Monophonic pitch correction: YIN pitch detection + TD-PSOLA resynthesis.
class TuneEngine
{
public:
    struct Settings { int key = 0; int scale = 2; float tune = 0.3f, human = 0.5f;
        int voice = 0;                       // auto, low male, male, female, soprano
        float vibrato = 1.f, flex = 0.f, formant = 0.f; };   // formant in semitones // scale: 0 maj, 1 min, 2 chromatic

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        maxP = (int) (sr / 70.0);
        latency = 3 * maxP + 64;
        size = 1; while (size < 8 * maxP + 64) size <<= 1;
        in.assign (size, 0.f); ola.assign (size, 0.f); weight.assign (size, 0.f); voicing.assign (size, 0.f); blend = 0.f;
        diff.assign (maxP + 1, 0.f); scoreBuffer.assign (maxP + 1, 0.f); frame.assign (2 * maxP, 0.f);
        n = 0; mark = maxP; synth = maxP; period = sr / 200.0; hop = 0;
        marks.fill ((double) maxP); markPeriod.fill (period); markCount = 1;
        times.fill (0); ratios.fill (1.0); ratioCount = 0;
        voiced = false; correction = 0.f; slow = 0.f; note = -1;
        sungMidi = tunedMidi = 0.f;
    }

    int getLatency() const { return latency; }
    float getSung() const  { return sungMidi; }   // 0 = no pitch
    float getTuned() const { return tunedMidi; }

    // returns the tuned sample; dry receives the input delayed by the same latency
    float process (float x, const Settings& s, float& dry)
    {
        at (in, n) = x;
        if (++hop >= 256 && n >= 2 * maxP) { hop = 0; analyse (s); }

        const double P = voiced ? period : sr / 200.0;

        // place pitch marks in the input, aligned by waveform similarity
        while ((double) n >= mark + 2.25 * P + 2.0)
        {
            mark = nextMark (mark, P);
            marks[markCount % marks.size()] = mark;
            markPeriod[markCount % marks.size()] = P;
            ++markCount;
        }

        // overlap-add grains at the new spacing
        while ((double) n - synth >= 2.0 * maxP)
        {
            size_t best = 0; double bestDist = 1e18;
            for (size_t i = 0; i < std::min (markCount, marks.size()); ++i)
            {
                const double d = std::abs (marks[i] - synth);
                if (d < bestDist) { bestDist = d; best = i; }
            }
            const double gp = markPeriod[best];
            const int half = (int) gp;
            const double stretch = std::pow (2.0, s.formant / 12.0);
            const long centre = (long) std::floor (synth);
            for (long j = centre - half; j <= centre + half + 1; ++j)
            {
                const double k = (double) j - synth;   // exact sub-sample position
                if (std::abs (k) >= gp) continue;
                const float w = 0.5f + 0.5f * (float) std::cos (3.14159265358979 * k / gp);
                at (ola, j)    += w * sample (marks[best] + k * stretch);
                at (weight, j) += w;
            }
            synth += gp / ratioAt (synth);
        }

        const long out = n - latency;
        float y = 0.f; dry = 0.f;
        if (out >= 0)
        {
            const float w = at (weight, out);
            y = w > 1e-3f ? at (ola, out) / std::max (w, 0.5f) : 0.f;
            dry = at (in, out);
            // consonants and breaths pass through untouched
            blend += (at (voicing, out) - blend) * (float) (1.0 - std::exp (-1.0 / (0.004 * sr)));
            y = dry + blend * (y - dry);
            at (ola, out) = 0.f; at (weight, out) = 0.f;
        }
        at (voicing, n - maxP) = voiced ? 1.f : 0.f;
        ++n;
        return y;
    }

private:
    float& at (std::vector<float>& v, long i) { return v[(size_t) i & (size_t) (size - 1)]; }
    float read (long i) { return i < 0 ? 0.f : at (in, i); }

    // ratio that belongs to the audio at time t (analysis results are stamped with analysis time; offset tuned by test)
    double ratioAt (double t) const
    {
        const size_t have = std::min (ratioCount, times.size());
        double newerT = 0, newerR = 1.0;
        for (size_t k = 1; k <= have; ++k)
        {
            const size_t i = (ratioCount - k) % times.size();
            if ((double) times[i] <= t)
                return k == 1 ? ratios[i] : ratios[i] + (newerR - ratios[i]) * (t - times[i]) / (newerT - times[i]);
            newerT = (double) times[i]; newerR = ratios[i];
        }
        return newerR;
    }

    void stamp (double r) { times[ratioCount % times.size()] = n; ratios[ratioCount % ratios.size()] = r; ++ratioCount; }

    // 4-point interpolation between samples
    float sample (double t)
    {
        const long i = (long) std::floor (t);
        const float f = (float) (t - (double) i);
        const float a = read (i - 1), b = read (i), c = read (i + 1), d = read (i + 2);
        return b + 0.5f * f * (c - a + f * (2*a - 5*b + 4*c - d + f * (3 * (b - c) + d - a)));
    }

    double nextMark (double last, double P)
    {
        if (! voiced) return last + P;
        const int range = std::max (2, (int) (P * 0.2)), half = (int) (P * 0.7);
        std::vector<float>& scores = scoreBuffer;
        int bestO = 0; float bestScore = -1e30f;
        for (int o = -range; o <= range; ++o)
        {
            float cr = 0.f, en = 1e-9f;
            for (int k = -half; k <= half; ++k)
            {
                const float b = sample (last + P + o + k);
                cr += sample (last + k) * b; en += b * b;
            }
            const float score = cr / std::sqrt (en);
            scores[(size_t) (o + range)] = score;
            if (score > bestScore) { bestScore = score; bestO = o; }
        }
        double fine = 0.0;
        if (bestO > -range && bestO < range)
        {
            const float l = scores[(size_t) (bestO + range - 1)], r = scores[(size_t) (bestO + range + 1)], den = l - 2 * bestScore + r;
            if (std::abs (den) > 1e-9f) fine = 0.5 * (l - r) / den;
        }
        return last + P + bestO + fine;
    }

    void analyse (const Settings& s)
    {
        for (int i = 0; i < 2 * maxP; ++i) frame[i] = read (n - 2 * maxP + 1 + i);
        float energy = 0.f;
        for (float v : frame) energy += v * v;

        float running = 0.f; int tau = 0;
        static const double low[5]  = { 70, 70, 90, 150, 220 };
        static const double high[5] = { 1000, 350, 550, 800, 1200 };
        const int voice = std::max (0, std::min (4, s.voice));
        const int from = std::max (2, (int) (sr / high[voice])), to = std::min (maxP, (int) (sr / low[voice]) + 1);
        diff[0] = 1.f;
        for (int t = 1; t <= maxP; ++t)
        {
            float d = 0.f;
            for (int i = 0; i < maxP; ++i) { const float e = frame[i] - frame[i + t]; d += e * e; }
            running += d;
            diff[t] = running > 0.f ? d * t / running : 1.f;
        }
        for (int t = from; t < to; ++t)
            if (diff[t] < 0.15f)
            {
                while (t + 1 < maxP && diff[t + 1] < diff[t]) ++t;
                tau = t; break;
            }

        if (tau == 0 || energy / frame.size() < 1e-6f)
        {
            voiced = false; correction = 0.f; note = -1; sungMidi = tunedMidi = 0.f;
            stamp (1.0);
            return;
        }

        const float a = diff[tau - 1], b = diff[tau], c = diff[tau + 1], den = a - 2 * b + c;
        period = tau + (std::abs (den) > 1e-9f ? 0.5 * (a - c) / den : 0.0);
        const float midi = 69.f + 12.f * (float) std::log2 (sr / period / 440.0);

        const float dt = (float) (256.0 / sr);
        if (! voiced || std::abs (midi - slow) > 1.5f) slow = midi;
        slow += (midi - slow) * (1.f - std::exp (-dt / 0.18f));
        voiced = true;

        // pick the scale note, with a little hysteresis so it does not flicker
        const int target = nearest (slow, s);
        if (note < 0 || ! allowed (note, s) || std::abs (slow - target) + 0.15f < std::abs (slow - note))
            note = target;

        // Tune sets speed and strength, Human loosens it, Flex leaves small misses alone
        float off = note - slow;
        off = std::copysign (std::max (0.f, std::abs (off) - 0.4f * s.flex), off);
        const float wanted = off * (0.6f + 0.4f * s.tune) * (1.f - 0.4f * s.human);
        const float time = 0.25f * (1.f - s.tune) * (1.f - s.tune);
        correction += (wanted - correction) * (time < 0.001f ? 1.f : 1.f - std::exp (-dt / time));

        // Vibrato scales the singer's own wobble: 0 flat, 1 untouched, 2 doubled
        const float total = correction + (s.vibrato - 1.f) * (midi - slow);
        stamp (std::pow (2.0, total / 12.0));
        sungMidi = midi; tunedMidi = midi + total;
    }

    static bool allowed (int midi, const Settings& s)
    {
        static const bool major[12] = { 1,0,1,0,1,1,0,1,0,1,0,1 };
        static const bool minor[12] = { 1,0,1,1,0,1,0,1,1,0,1,0 };
        const int pc = ((midi - s.key) % 12 + 12) % 12;
        return s.scale == 2 || (s.scale == 0 ? major[pc] : minor[pc]);
    }

    static int nearest (float midi, const Settings& s)
    {
        const int centre = (int) std::lround (midi);
        int best = centre; float dist = 99.f;
        for (int m = centre - 2; m <= centre + 2; ++m)
            if (allowed (m, s) && std::abs (midi - m) < dist) { dist = std::abs (midi - m); best = m; }
        return best;
    }

    double sr = 44100, period = 220, synth = 0;
    int maxP = 551, latency = 1717, size = 8192, hop = 0, note = -1;
    long n = 0;
    double mark = 0;
    size_t markCount = 0;
    std::array<long, 128> times {};
    std::array<double, 128> ratios {};
    size_t ratioCount = 0;
    std::array<double, 16> marks {};
    std::array<double, 16> markPeriod {};
    std::vector<float> scoreBuffer, in, ola, weight, voicing, diff, frame;
    float blend = 0;
    bool voiced = false;
    float correction = 0, slow = 0, sungMidi = 0, tunedMidi = 0;
};
