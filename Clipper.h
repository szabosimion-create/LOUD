#pragma once
#include <algorithm>
#include <cmath>

// Statikus (memória nélküli) lekerekítő: nincs attack/release, ezért nem pumpál.
namespace blanto
{
    // knee: az a pont (a plafonhoz képest), ahonnan a csúcsot kerekíteni kezdi
    inline float kneeForEdge (int edge) { return edge == 0 ? 0.35f : edge == 1 ? 0.65f : 0.95f; }

    inline float shave (float x, float ceiling, float knee)
    {
        const float t = ceiling * knee;
        const float a = std::abs (x);
        if (a <= t) return x;
        const float room = ceiling - t;
        return std::copysign (t + room * std::tanh ((a - t) / room), x);
    }

    constexpr float maxDriveDb = 18.0f;
    inline float driveDbForLoud (float loud) { return loud * 0.01f * maxDriveDb; }
}
