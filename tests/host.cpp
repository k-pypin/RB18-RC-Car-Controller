// SPDX-License-Identifier: GPL-3.0-or-later
#include "control.hpp"
#include "wave.hpp"
#include <cassert>
#include <cstdio>
#include <string>
#include <vector>
using namespace rastar;

void test_control() {
    Control rc;
    assert(rc.due(0, true) == -1 && !rc.drive(1, 0));
    assert(rc.arm(Band::high, 1, false));
    assert(rc.due(2, true) == -1);
    assert(rc.drive(5, 10) && rc.due(10, true) == 5);
    assert(rc.due(11, true) == -1);
    assert(rc.drive(9, 100010) && rc.due(100010, true) == 9);
    assert(rc.due(300010, true) == 0 && !rc.armed());
    assert(!rc.drive(1, 300011));
    assert(rc.due(320010, true) == 0 && rc.due(340010, true) == 0);
    assert(rc.due(360010, true) == -1);
    assert(rc.arm(Band::low, 400000, true));
    assert(rc.due(400001, true) == 0 && rc.due(500000, true) == -1);
    assert(rc.arm(Band::low, 500001, false) && rc.drive(10, 500002));
    assert(rc.due(500003, false) == 0 && !rc.armed());
    Control invalid;
    assert(invalid.arm(Band::high, 0, false) && invalid.drive(1, 5));
    assert(!invalid.drive(3, 6) && invalid.due(7, true) == 0);
    Control late;
    assert(late.arm(Band::high, 0, false) && !late.drive(1, 1000000));
    Lines input;
    std::vector<unsigned> parsed;
    for (char ch : std::string("GO 10\r\nGO 2x\nGO 4\n") + std::string(80, 'x') + "GO 1\nGO 0\n")
        input.feed(ch, [&](auto s) { parsed.push_back(parse_go(s)); });
    assert((parsed == std::vector<unsigned>{10,16,4,16,0}));
}

int main(int argc, char** argv) {
    test_control();
    assert(argc == 2);
    FILE* out = std::fopen(argv[1], "wb");
    assert(out);
    const Modulator mod;
    constexpr uint64_t expected[] = {
        0x0fe316cd7,0x0ee217d95,0x0de114e53,0,0x0be7129df,
        0x0ae61389d,0x09e510b5b,0,0x07eb1e6c7,0x06ea1f785,0x05e91c443
    };
    unsigned count = 0;
    for (unsigned m = 0; m < 16; ++m) {
        if (!valid(m)) {
            assert(frame(m, Band::low) == Frame{});
            continue;
        }
        for (Band band : {Band::high, Band::low}) {
            auto data = frame(m, band);
            uint64_t tail = 0;
            for (unsigned i = 11; i < 16; ++i) tail = (tail << 8) | data[i];
            if (band == Band::high) assert(tail == expected[m] << 4);
            std::vector<uint32_t> a(LOOP_SAMPLES), b(LOOP_SAMPLES), flat(samples);
            mod.load(data, a.data(), b.data());
            mod.generate(data, [&](unsigned n, uint32_t word) { flat.at(n) = word; });
            for (unsigned sw : {OVERLAP_US, SWITCH_US, 400u}) {
                for (unsigned n = 0; n < STOP_US * sps; ++n) {
                    uint32_t word = (n < sw * sps ? a : b)[n % LOOP_SAMPLES];
                    assert(word == (n < samples ? flat.at(n) : 0));
                    assert(word < (1u << 20));
                }
            }
            assert(std::fwrite(flat.data(), 4, samples, out) == samples);
            ++count;
        }
    }
    assert(count == 18 && std::fclose(out) == 0);
    std::puts("PASS: control, parser, captured tails, 18 waveforms x 3 bank timings");
}
