target_sources(taller_server_lib
    PRIVATE
    # .cpp files
    ./inventory.cpp

    PUBLIC
    ./inventory.h
    ./inventory_status.h
    ./item/item.h

    # .h files
    )
