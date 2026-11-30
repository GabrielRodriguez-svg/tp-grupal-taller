target_sources(taller_common
    PRIVATE
    json_manager.cpp
    map_loader.cpp
    trigger_target.cpp
    zone_loader.cpp

    prices_config.cpp
    toml_loader.cpp
    enemies_config.cpp

    PUBLIC
    file_error.h
    json_error.h
    json_manager.h
    loader_constants.h
    map_loader.h
    trigger_target.h
    zone_loader.h

    price_config.h
    prices_config.h
    toml_loader.h
    enemy_config.h
    enemies_config.h

    player_config.h
    quality_config.h
    trap_config.h
    game_config.h

)
