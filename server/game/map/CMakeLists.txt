target_sources(taller_server_lib
    PRIVATE
    # .cpp files
    dimension.cpp
    game_map.cpp
    layer_manager.cpp
    layer.cpp
    load_maps.cpp
    properties.cpp
    subzone.cpp
    tile_position.cpp
    tile.cpp
    zone_manager.cpp
    zone.cpp



    #zone_validator.cpp

    PUBLIC

    # .h files
    dimension.h
    game_map.h
    layer_manager.h
    layer.h
    load_maps.h
    properties.h
    property.h
    subzone.h
    tile_position.h
    tile.h
    zone_manager.h
    zone.h
    zone_location.h


    error/dimension_error.h
    error/directory_error.h
    error/empty_error.h
    error/layer_error.h
    error/map_not_found_error.h
    error/non_exist_config_error.h
    error/non_exist_error.h
    error/zone_error.h
)

add_subdirectory(runtime)
