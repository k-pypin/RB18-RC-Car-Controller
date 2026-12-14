// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "frame.hpp"
#include <string_view>

namespace rastar {
class Control {
    int64_t expires = 0;
    int64_t next = 0;
    unsigned neutral = 0;
    bool active = false;
    unsigned mask = 0;
public:
    static constexpr int64_t timeout_us = 200000;
    static constexpr int64_t period_us = 20000;
    Band band = Band::high;

    bool armed() const { return expires != 0; }
    bool stopping() const { return neutral != 0; }
    void stop() {
        if (active) {
            neutral = 3;
            next = 0;
        }
        active = false;
        expires = 0;
        mask = 0;
    }

    void tick(int64_t now, bool connected) {
        if (armed() && (!connected || now >= expires)) stop();
    }

    // One-shot neutral is useful for instrument checks, without enabling GO.
    bool arm(Band selected, int64_t now, bool probe) {
        if (armed() || stopping()) return false;
        band = selected;
        next = 0;
        if (probe) neutral = 1;
        else expires = now + 1000000;
        return true;
    }

    bool drive(unsigned value, int64_t now) {
        tick(now, true);
        if (!armed() || !valid(value)) {
            stop();
            return false;
        }
        mask = value;
        active = true;
        expires = now + timeout_us;
        return true;
    }

    int due(int64_t now, bool connected) {
        tick(now, connected);
        if (now < next || (!active && !neutral)) return -1;
        next = now + period_us;
        if (neutral) --neutral;
        return int(mask);
    }
};

class Lines {
    char buf[24]{};
    unsigned used = 0;
    bool discard = false;
public:
    void clear() { used = 0; discard = false; }
    template<class Handler>
    void feed(char ch, Handler handle) {
        if (ch == '\n') {
            if (!discard) {
                if (used && buf[used - 1] == '\r') --used;
                handle(std::string_view(buf, used));
            }
            clear();
        } else if (!discard) {
            if (used == sizeof buf || ((ch < ' ' || ch > '~') && ch != '\r')) {
                discard = true;
                handle(std::string_view{});
            } else buf[used++] = ch;
        }
    }
};

constexpr unsigned parse_go(std::string_view line) {
    if (line == "GO 10") return 10;
    if (line.size() == 4 && line.substr(0, 3) == "GO " && line[3] >= '0' && line[3] <= '9')
        return unsigned(line[3] - '0');
    return 16;
}
} // namespace rastar
