#ifndef __CONSTANTS_H__
#define __CONSTANTS_H__

#include <chrono>
#include <cstdint>
#include <string>
#include <string_view>

using UserID = uint16_t;
using GameID = uint16_t;
using SubzoneID = uint8_t;
using MapID = uint8_t;

constexpr int MAX_PLAYERS = 4;

constexpr std::string_view GAME_NAME = "Stardew Valley";
constexpr int SCREEN_WIDTH = 960;
constexpr int SCREEN_HEIGHT = 960;

constexpr std::string_view PUERTO = "8080";
constexpr std::string_view DIRECCION = "localhost";

constexpr int TICKS_PER_SECOND = 30;
constexpr std::chrono::nanoseconds TICK_PERIOD{
        1'000'000'000 / TICKS_PER_SECOND};  // tiempo que pasa entre un tick y otro.
                                            // Por ahora 30 ticks por segundo
                                            // mil millones ns = 1 segundo
constexpr int REAL_DAY_SECONDS = 840;
constexpr int DAY_LENGTH_MINUTES = 1200;
constexpr int TICKS_PER_DAY = REAL_DAY_SECONDS * TICKS_PER_SECOND;
static_assert(TICKS_PER_DAY % DAY_LENGTH_MINUTES == 0);
constexpr int TICKS_PER_GAME_MINUTE = TICKS_PER_DAY / DAY_LENGTH_MINUTES;

constexpr int GROWTH_STAGES = 6;  // las etapas de crecimiento de las plantas que representan los
                                  // sprites desde semilla hasta lista

#endif  // __CONSTANTS_H__
