target_sources(taller_common
    PRIVATE
    # .cpp files
    printer.cpp

    liberror.cpp
    resolvererror.cpp

    loader/zone_loader.cpp
    loader/map_loader.cpp
    loader/trigger_target.cpp
    loader/json_manager.cpp


    PUBLIC
    # .h files
    constants.h

    printer.h

    protocol/inventory/crop_type.h
    protocol/inventory/item_info.h
    protocol/inventory/item_type.h
    protocol/inventory/quality.h
    protocol/inventory/seed_type.h
    protocol/inventory/tool_type.h

    loader/zone_loader.h
    loader/map_loader.h
    loader/trigger_target.h
    loader/json_manager.h
    loader/loader_constants.h
    loader/file_error.h
    loader/json_error.h

    )
