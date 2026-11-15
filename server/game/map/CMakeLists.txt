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
    tile_properties.cpp
    zone_manager.cpp
    #zone_validator.cpp
    position.cpp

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
    tile_properties.h
    zone_manager.h
    #zone_validator.h
    property.h
    position.h

    error/dimension_error.h
    error/directory_error.h
    error/empty_error.h
    error/layer_error.h
    error/map_not_found_error.h
    error/non_exist_config_error.h
    error/non_exist_error.h
    error/zone_error.h


)
