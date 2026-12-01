target_sources(taller_server_lib
    PRIVATE
    # .cpp files
    inventory.cpp
    chest.cpp

    item/item_factory.cpp
    item/chest_item.cpp

    item/seed/seed.cpp
    item/crop/crop.cpp
    item/decoration/decoration.cpp
    item/ore/ore.cpp
    item/product/product.cpp

    item/tool/sword.cpp
    item/tool/shovel.cpp
    item/tool/watering_can.cpp
    item/tool/pickaxe.cpp


    PUBLIC
    inventory.h
    inventory_status.h
    chest.h

    item/item.h
    item/drop.h
    item/item_factory.h
    item/chest_item.h


    item/seed/seed.h
    item/crop/crop.h

    item/decoration/decoration.h
    item/tool/tool.h
    item/tool/sword.h
    item/tool/shovel.h
    item/tool/watering_can.h
    item/tool/pickaxe.h

    item/ore/ore.h
    item/product/product.h


    # .h files
    )
