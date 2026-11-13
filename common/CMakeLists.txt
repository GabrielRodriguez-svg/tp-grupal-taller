target_sources(taller_common
    PRIVATE
    # .cpp files
    liberror.cpp
    resolvererror.cpp
    PUBLIC
    # .h files
    constants.h
    protocol/inventory/crop_type.h
    protocol/inventory/item_info.h
    protocol/inventory/item_type.h
    protocol/inventory/quality.h
    protocol/inventory/seed_type.h
    protocol/inventory/tool_type.h

    )
