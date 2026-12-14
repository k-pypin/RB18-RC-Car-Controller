// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "control.hpp"

namespace rastar {
// The HTTP task changes intent. Only the radio task polls due() and touches PHY.
class Remote {
    int owner = -1;
    bool ready = false;
    bool failed = false;
    int64_t deadline = 0;
    int64_t next = 0;
    unsigned motion = 0;
    unsigned neutrals = 0;
    void release_keys() {
        if (motion) {
            neutrals = 3;
            motion = 0;
            next = 0;
        }
    }
    void stop() {
        owner = -1;
        release_keys();
    }
public:
    void tick(int64_t now, bool connected) {
        if (owner >= 0 && (!connected || now >= deadline)) stop();
    }
    void disconnect(int fd) {
        if (owner == fd) stop();
    }
    bool needs_init() const { return owner >= 0 && !ready && !failed; }
    void initialized(bool ok) {
        ready = ok;
        if (!ok) fault();
    }
    void fault() {
        stop();
        failed = true;
        neutrals = 0;
    }

    std::string_view input(int fd, std::string_view cmd, int64_t now) {
        tick(now, true);
        if (failed) return "FAULT";
        if (cmd == "STOP") {
            stop();
            return "SAFE";
        }
        if (owner >= 0 && owner != fd) return "BUSY";
        if (cmd == "ARM" && owner < 0) {
            owner = fd;
            deadline = now + Control::timeout_us;
        } else if (cmd != "STATUS") {
            if (owner != fd) return "SAFE";
            unsigned mask = parse_go(cmd);
            if (!valid(mask) || (mask && !ready)) {
                stop();
                return "SAFE";
            }
            deadline = now + Control::timeout_us;
            if (mask == 0) release_keys();
            else {
                motion = mask;
                neutrals = 0;
            }
        }
        if (owner < 0) return "SAFE";
        return !ready ? "WAIT" : motion ? "DRIVE" : "READY";
    }
    int due(int64_t now, bool connected) {
        tick(now, connected);
        if (!ready || failed || now < next || (!motion && !neutrals)) return -1;
        next = now + Control::period_us;
        if (neutrals) --neutrals;
        return int(motion);
    }
    bool current(int value, int64_t now, bool connected) {
        tick(now, connected);
        return !failed && int(motion) == value;
    }
};
} // namespace rastar
