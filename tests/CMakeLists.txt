target_sources(taller_tests
    PRIVATE
    # .cpp files
    server/game/inventory/inventory_test.cpp
    main.cpp

    PUBLIC
    # .h files
    server/game/inventory/item/fake_item.h
    server/game/inventory/item/mock_item.h


    )
