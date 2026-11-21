#include "game/frame_limiter.h"

#include <thread>

namespace {
constexpr int FPS = 60;
constexpr std::chrono::nanoseconds FRAME_DURATION =
        std::chrono::nanoseconds(std::chrono::seconds(1)) / FPS;
}  // namespace

FrameLimiter::FrameLimiter(): frame_start(Clock::now()) {}

void FrameLimiter::wait() {
    auto elapsed = Clock::now() - frame_start;
    auto rest = FRAME_DURATION - elapsed;

    if (rest < Clock::duration::zero()) {
        auto behind = -rest;
        auto lost_frames = behind / FRAME_DURATION;
        rest = FRAME_DURATION - (behind % FRAME_DURATION);
        frame_start += lost_frames * FRAME_DURATION;
    }

    std::this_thread::sleep_for(rest);
    frame_start += FRAME_DURATION;
}
