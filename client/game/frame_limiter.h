#ifndef CLIENT_GAME_FRAME_LIMITER_H_
#define CLIENT_GAME_FRAME_LIMITER_H_

#include <chrono>

/*
    Clase que implementa el Constant Rate Loop.
*/
class FrameLimiter {
private:
    using Clock = std::chrono::steady_clock;

    Clock::time_point frame_start;

public:
    FrameLimiter();

    void wait();
};

#endif  // CLIENT_GAME_FRAME_LIMITER_H_
