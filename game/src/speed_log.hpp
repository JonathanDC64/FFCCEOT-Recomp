// The game's real speed, for the log: a report of a slow game then says how slow, and which part of a frame takes the
// time. One line for the first stretch measured, one when the speed drops or recovers, and one a minute while it is low.
#pragma once

#include <cstdio>
#include <string>

class SpeedLog {
public:
    // Time spent since the last frame() (milliseconds).
    void present(double ms) { present_ms_ += ms, presents_++; }
    void blend(double ms) { blend_ms_ += ms; }

    // An emulated frame was shown, at `now` (seconds). True when a stretch is over and line() is worth logging.
    bool frame(double now, double frame_seconds, double emu_ms) {
        if (from_ < 0) return restart(now), false;
        frames_++;
        emu_ms_ += emu_ms;
        const double elapsed = now - from_;
        if (elapsed < kStretch) return false;
        if (elapsed > 2 * kStretch) return restart(now), false;  // (the PC slept, or a debugger held the program)
        const double speed = frames_ * frame_seconds / elapsed;
        const bool slow = speed < 0.95;
        const bool log = !logged_ || slow != slow_ || (slow && now - logged_at_ >= 60.0);
        if (log) {
            char text[200];
            std::snprintf(text, sizeof text,
                          "speed: %.0f%% (a frame: emulation %.1f ms, presenting %.1f ms in %.1f pictures, 3D blending %.1f ms)",
                          speed * 100.0, emu_ms_ / frames_, present_ms_ / frames_, double(presents_) / frames_,
                          blend_ms_ / frames_);
            line_ = text;
            logged_ = true;
            logged_at_ = now;
        }
        slow_ = slow;
        restart(now);
        return log;
    }
    const std::string& line() const { return line_; }

    // Leaves out the time until the next frame() (the logos run at their own speed).
    void pause() { from_ = -1; }

private:
    static constexpr double kStretch = 10.0;  // seconds

    void restart(double now) {
        from_ = now;
        frames_ = presents_ = 0;
        emu_ms_ = present_ms_ = blend_ms_ = 0;
    }

    double from_ = -1, logged_at_ = 0;
    int frames_ = 0, presents_ = 0;
    double emu_ms_ = 0, present_ms_ = 0, blend_ms_ = 0;
    bool logged_ = false, slow_ = false;
    std::string line_;
};

// Whether the game keeps up with the DS. Once it has been found slow it stays so until reset(): what is done about it
// makes the game faster, and undoing that would make it slow again.
class KeepUp {
public:
    // An emulated frame was shown, at `now` (seconds). True when the game has just been found slow.
    bool frame(double now, double frame_seconds) {
        if (slow_) return false;
        if (from_ < 0) return restart(now), false;
        frames_++;
        const double elapsed = now - from_;
        if (elapsed < kStretch) return false;
        speed_ = frames_ * frame_seconds / elapsed;
        slow_ = speed_ < 0.9 && elapsed < 4 * kStretch;  // (longer: the program was held up, not slow)
        restart(now);
        return slow_;
    }
    bool slow() const { return slow_; }
    double speed() const { return speed_; }  // 1 = the DS's, over the last stretch
    void reset() { from_ = -1, slow_ = false; }

private:
    static constexpr double kStretch = 1.5;  // seconds

    void restart(double now) { from_ = now, frames_ = 0; }

    double from_ = -1, speed_ = 1;
    int frames_ = 0;
    bool slow_ = false;
};
