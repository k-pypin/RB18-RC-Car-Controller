// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
#include <cstdint>

namespace rastar {
enum class Band : unsigned { low = 4, high = 8 };  // PHY channel at 2427 or 2447 MHz
constexpr bool valid(unsigned mask) {
    return mask < 16 && (mask & 3) != 3 && (mask & 12) != 12;
}

constexpr std::array<uint8_t, 8> sync_word{0xaa,0xaa,0xaa,0xaa,0x75,0xb5,0x47,0x21};
constexpr unsigned payload_bits = 124;
using Frame = std::array<uint8_t, 16>; // last four bits are padding, never sent

constexpr uint16_t check(unsigned mask) {
    unsigned value = 0xcd7;
    for (unsigned k = 0; k < 4; ++k)
        if (mask & (1u << k)) value ^= 0x142u << k;
    return value & 0xfff;
}

constexpr Frame frame(unsigned mask, Band band) {
    if (!valid(mask)) return {};
    if (band == Band::high) {
        const auto crc = check(mask);
        return {0xa1,0xde,0x10,0x10,0x1e,0xcb,0x94,0x05,0xd9,0x34,0xf7,
                uint8_t(0x0f ^ mask), uint8_t(0xe3 ^ mask), uint8_t(0x16 ^ mask),
                uint8_t(crc >> 4), uint8_t(crc << 4)};
    }
    // Measured 36-bit suffixes. Do not extrapolate the upper channel's XOR.
    constexpr uint64_t tails[] = {
        0x2fe73dda1,0x2ee63cce3,0x2de53ff25,0,0x2be13bccb,0x2ae03ad89,
        0x29e238c7e,0,0x27ef357b1,0x26ee346f3,0x25ed37535
    };
    const auto v = tails[mask];
    return {0xa1,0xde,0x90,0x10,0x1e,0xcb,0x94,0x05,0xde,0x81,0xe2,
            uint8_t(v >> 28), uint8_t(v >> 20), uint8_t(v >> 12),
            uint8_t(v >> 4), uint8_t(v << 4)};
}

constexpr unsigned frame_us = 64 + 4 * payload_bits;
constexpr auto symbols(const Frame& payload) {
    std::array<int8_t, frame_us> out{};
    for (unsigned i = 0; i < 64; ++i)
        out[i] = (sync_word[i / 8] & (0x80 >> (i % 8))) ? 1 : -1;
    for (unsigned i = 0; i < payload_bits; ++i) {
        const int8_t sign = (payload[i / 8] & (0x80 >> (i % 8))) ? 1 : -1;
        const unsigned n = 64 + 4 * i;
        out[n] = out[n + 1] = sign;
        out[n + 2] = out[n + 3] = -sign;
    }
    return out;
}
} // namespace rastar
