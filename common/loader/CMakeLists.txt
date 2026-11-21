target_sources(taller_common
    PRIVATE
    json_manager.cpp
    map_loader.cpp
    trigger_target.cpp
    zone_loader.cpp

    PUBLIC
    file_error.h
    json_error.h
    json_manager.h
    loader_constants.h
    map_loader.h
    trigger_target.h
    zone_loader.h
)
