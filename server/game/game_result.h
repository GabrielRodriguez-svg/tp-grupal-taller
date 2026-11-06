#ifndef __GAME_RESULT_H__
#define __GAME_RESULT_H__

enum class AddPlayerResult {
    OK,
    NAME_TAKEN,
    GAME_FULL,
};

enum class ReconnectPlayerResult { OK, PLAYER_NOT_FOUND, ALREADY_CONNECTED };

#endif  // __GAME_RESULT_H__
