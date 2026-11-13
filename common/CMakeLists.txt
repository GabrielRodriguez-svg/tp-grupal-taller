# target_sources(taller_common
#     PRIVATE
#     # .cpp files
#     main.cpp
#     PUBLIC
#     # .h files
#     constants.h
#     )

target_sources(taller_common
    PRIVATE
    # .cpp files
    liberror.cpp
    resolvererror.cpp
    PUBLIC
    # .h files
    constants.h
    )
