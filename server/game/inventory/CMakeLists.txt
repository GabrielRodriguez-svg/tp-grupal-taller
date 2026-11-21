target_sources(taller_server_lib
    PRIVATE
    # .cpp files
    inventory.cpp

    item/seed/seed.cpp
    item/crop/crop.cpp


    PUBLIC
    inventory.h
    inventory_status.h

    item/item.h


    item/seed/seed.h
    item/crop/crop.h

    # .h files
    )
