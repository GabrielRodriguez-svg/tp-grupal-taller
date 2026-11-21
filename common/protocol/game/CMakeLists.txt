target_sources(taller_common
    PRIVATE

    PUBLIC

    client_to_server/chest_transfer.h
    client_to_server/day_ok.h
    client_to_server/donate_coins.h
    client_to_server/interact_entity.h
    client_to_server/interact_tile.h
    client_to_server/kind.h
    client_to_server/move.h
    client_to_server/req_multiplayer_code.h
    client_to_server/send_chat.h
    client_to_server/swap_slots.h
    client_to_server/use_item.h

    server_to_client/action_result.h
    server_to_client/entity_added.h
    server_to_client/entity_removed.h
    server_to_client/server_msg.h
    server_to_client/snapshot.h
    server_to_client/zone_info.h
    server_to_client/zone_state.h

    direction.h
    game_info.h
    game_operations.h
    animal_type.h
)
