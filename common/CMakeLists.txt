target_sources(taller_common
    PRIVATE
    # .cpp files
    printer.cpp
    input.cpp

    liberror.cpp
    resolvererror.cpp
    resolver.cpp
    socket.cpp
    protocol.cpp




    loader/zone_loader.cpp
    loader/map_loader.cpp
    loader/trigger_target.cpp
    loader/json_manager.cpp


    PUBLIC
    # .h files
    constants.h

    printer.h
    input.h

    liberror.h
    resolvererror.h
    resolver.h
    socket.h
    thread.h
    queue.h
    zone_id.h
    protocol.h
    player_id.h
    game_id.h


    #lobby
    protocol/lobby/resume_request.h
    protocol/lobby/appearance_dto.h
    protocol/lobby/appearance_ids.h
    protocol/lobby/join_request.h
    protocol/game_operations.h
    protocol/lobby/lobby_protocol.h

    # game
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

    socket_closed_error.h


    )
