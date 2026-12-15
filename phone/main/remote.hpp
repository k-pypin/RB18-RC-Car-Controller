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
    int64_t earliest_drive = 0;
    static constexpr int64_t change_gap_us = 6000;
    bool changed = false;
    unsigned motion = 0;
    unsigned neutrals = 0;
    bool idle_pending = false;
    unsigned profile = 0;
    Band upcoming = Band::high;
    bool dual() const { return profile & 2; }
    bool keep_alive() const { return owner >= 0 && (profile & 1); }
    void release_keys() {
        if (motion) {
            neutrals = dual() ? 6 : 3;
            motion = 0;
            changed = true;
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
        const bool selected = cmd.size() == 5 && cmd.substr(0,4) == "ARM " &&
                              cmd[4] >= '0' && cmd[4] <= '3';
        if ((cmd == "ARM" || selected) && owner < 0) {
            const unsigned requested = selected ? unsigned(cmd[4]-'0') : 0;
            if (neutrals && profile != requested) return "SAFE";
            profile = requested;
            if (!neutrals) {
                upcoming = Band::high;
                next = 0;
            }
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
            else if (mask != motion) {
                // A new input preempts the repeat timer. Bound rapid steering changes.
                next = earliest_drive;
                changed = true;
                motion = mask;
                neutrals = 0;
            }
        }
        if (owner < 0) return "SAFE";
        return !ready ? "WAIT" : motion ? "DRIVE" : "READY";
    }
    int due(int64_t now, bool connected, Band* band = nullptr) {
        tick(now, connected);
        if (!ready || failed || now < next || (!motion && !neutrals && !keep_alive())) return -1;
        if (band) *band = upcoming;
        upcoming = dual() && upcoming == Band::high ? Band::low : Band::high;
        // Send the other channel promptly on transitions, then resume normal cadence.
        next = now + (dual() && changed ? change_gap_us : Control::period_us);
        earliest_drive = now + change_gap_us;
        changed = false;
        idle_pending = !motion && !neutrals;
        if (neutrals) --neutrals;
        return int(motion);
    }
    bool current(int value, int64_t now, bool connected) {
        tick(now, connected);
        return !failed && int(motion) == value && (!idle_pending || keep_alive());
    }
};
} // namespace rastar
