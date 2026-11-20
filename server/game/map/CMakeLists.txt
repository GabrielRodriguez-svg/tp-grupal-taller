target_sources(taller_server_lib
    PRIVATE
    # .cpp files
    "zone.cpp"
    "tile.cpp"
    "dimension.cpp"
    game_map.cpp
    layer_manager.cpp
    layer.cpp
    load_maps.cpp
    subzone.cpp
    zone_manager.cpp
    properties.cpp
    tile_position.cpp
    #zone_validator.cpp

    PUBLIC

    # .h files
    "zone.h"
    "tile.h"
    "dimension.h"
    game_map.h
    layer_manager.h
    layer.h
    load_maps.h
    subzone.h
    zone_manager.h
    #zone_validator.h
    properties.h
    tile_position.h
    property.h




    error/dimension_error.h
    error/directory_error.h
    error/empty_error.h
    error/layer_error.h
    error/map_not_found_error.h
    error/non_exist_config_error.h
    error/non_exist_error.h
    error/zone_error.h


)
