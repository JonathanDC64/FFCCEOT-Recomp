// The speed line in the log, and finding out that the game does not keep up.
#include "speed_log.hpp"

#include <cstdio>

namespace {

int failures = 0;
void check(bool ok, const char* what) {
    if (!ok) std::printf("FAILED: %s\n", what), failures++;
}

constexpr double kFrame = 1.0 / 60;

// Shows frames for `seconds` at `speed`; how many times the log had a line, or the game was found slow.
template <class F> int run(double& now, double seconds, double speed, F frame) {
    int hits = 0;
    for (const double end = now + seconds; now < end; now += kFrame / speed) hits += frame(now);
    return hits;
}

}  // namespace

int main() {
    {
        SpeedLog log;
        double now = 5;
        auto frame = [&](double t) { return log.present(2), log.present(2), log.blend(3), log.frame(t, kFrame, 4); };
        check(run(now, 60, 1.0, frame) == 1, "full speed is logged once");
        check(log.line() == "speed: 100% (a frame: emulation 4.0 ms, presenting 4.0 ms in 2.0 pictures, 3D blending 3.0 ms)",
              "the line");
        check(run(now, 21, 0.5, frame) == 1, "a drop is logged once");
        check(log.line().rfind("speed: 5", 0) == 0, "the line when slow");
        check(run(now, 130, 0.5, frame) == 2, "and then once a minute");
        check(run(now, 40, 1.0, frame) == 1, "the recovery is logged once");
        now += 100;
        check(run(now, 30, 1.0, frame) == 0, "a pause of the PC is not a slow game");
    }
    {
        KeepUp keep;
        double now = 5;
        auto frame = [&](double t) { return keep.frame(t, kFrame); };
        check(run(now, 30, 1.0, frame) == 0 && !keep.slow(), "full speed keeps up");
        now += 10;
        check(run(now, 10, 1.0, frame) == 0 && !keep.slow(), "a pause is not slow");
        check(run(now, 10, 0.5, frame) == 1 && keep.slow(), "half speed is found once");
        check(keep.speed() > 0.4 && keep.speed() < 0.9, "the speed measured");  // (the stretch may start at full speed)
        check(run(now, 10, 1.0, frame) == 0 && keep.slow(), "slow stays slow");
        keep.reset();
        check(run(now, 10, 1.0, frame) == 0 && !keep.slow(), "until reset");
        check(run(now, 10, 0.05, frame) == 1, "very slow (3 fps) is found too");
    }
    if (!failures) std::printf("ok\n");
    return failures != 0;
}
