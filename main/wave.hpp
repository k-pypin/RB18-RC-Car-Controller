// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "frame.hpp"
#include "timing.h"
#include <cmath>
#include <numbers>

namespace rastar {
constexpr unsigned sps = 40; // samples per microsecond
constexpr unsigned lead_us = LEAD_US, trail_us = TRAIL_US;
constexpr unsigned samples = (lead_us + frame_us + trail_us) * sps;
constexpr unsigned wrap = samples - LOOP_SAMPLES;
static_assert(LOOP_SAMPLES % 256 == 0 && LOOP_SAMPLES <= 16128);
static_assert(samples > LOOP_SAMPLES && samples < STOP_US * sps);
static_assert(STOP_US * sps < LOOP_SAMPLES + SWITCH_US * sps);
static_assert(SWITCH_US * sps < LOOP_SAMPLES);

// Continuous-phase DDS. The precomputed Gaussian step response is truncated
// at +/- 1 us. Adjacent edges add linearly, including the change of bit rate.
class Modulator {
    std::array<int16_t, 1024> sine{};
    std::array<float, sps> edge{};
    static constexpr int amplitude = 32;
public:
    Modulator() {
        constexpr double pi = std::numbers::pi;
        constexpr double bt = 0.45; // design approximation at 1 Mbit/s
        const double sigma = std::sqrt(std::log(2.0)) / (2 * pi * bt);
        for (unsigned i = 0; i < sps; ++i)
            edge[i] = float(0.5 * std::erfc((i + 0.5) / (sps * sigma * std::sqrt(2.0))));
        for (unsigned i = 0; i < sine.size(); ++i)
            sine[i] = int16_t(std::lround(amplitude * std::sin(2 * pi * i / sine.size())));
    }

    template<class Sink>
    void generate(const Frame& payload, Sink sink) const {
        const auto seq = symbols(payload);
        const auto level = [&](int us) {
            us -= int(lead_us);
            return (us < 0 || us >= int(frame_us)) ? 1 : int(seq[us]);
        };
        uint32_t phase = 0;
        for (int us = 0; us < int(samples / sps); ++us) {
            const int current = level(us);
            const int before = level(us - 1) - current;
            const int after = level(us + 1) - current;
            for (unsigned j = 0; j < sps; ++j) {
                const float shaped = current + before * edge[j] + after * edge[sps - 1 - j];
                // Nominal RF channel center minus 900 kHz, deviation +/-434 kHz.
                float offset = 434000.f * shaped;
#ifdef RASTAR_CAPTURE_TIMING
                // Steady tones measured relative to 2446.1 MHz in forward_16msps.
                // Retain the Gaussian transition at the last Manchester edge.
                if (us < int(lead_us) || us >= int(lead_us + frame_us + 1))
                    offset = 356000.f;
#endif
                const auto step = int32_t((-900000.f + offset) *
                                          (4294967296.f / 40000000.f));
                const unsigned idx = phase >> 22;
                const unsigned i = unsigned(sine[(idx + 256) & 1023]) & 1023;
                const unsigned q = unsigned(sine[idx]) & 1023;
                sink(us * sps + j, i | (q << 10));
                phase += uint32_t(step);
            }
        }
    }

    void load(const Frame& payload, volatile uint32_t* first, volatile uint32_t* second) const {
        // Same modulo address in both banks, except for the wrapped suffix.
        // Keep a zero guard after the last sample, before the overlap starts.
        constexpr unsigned overlap = OVERLAP_US * sps;
        static_assert(wrap < overlap && STOP_US * sps - LOOP_SAMPLES < overlap);
        static_assert(overlap < SWITCH_US * sps);
        for (unsigned i = wrap; i < overlap; ++i) second[i] = 0;
        generate(payload, [&](unsigned n, uint32_t word) {
            if (n < LOOP_SAMPLES) first[n] = word;
            if (n >= overlap) second[n % LOOP_SAMPLES] = word;
        });
    }
};
} // namespace rastar
