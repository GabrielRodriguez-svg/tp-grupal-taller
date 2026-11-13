target_sources(taller_server_lib
    PRIVATE
    # .cpp files
    ./inventory.cpp

    PUBLIC
    ./inventory.h
    ./inventory_status.h
    ./item/item.h
    ./item/item_info.h
    ./item/item_type.h

    # .h files
    )
