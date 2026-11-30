target_sources(taller_server_lib
    PRIVATE
    # .cpp files
    entity.cpp
    player/appearance.cpp
    player/player.cpp
    player/vitals.cpp
    player/wallet.cpp
    player/movement.cpp
    animal/animal.cpp
    collision_checket.cpp
    enemy/enemy.cpp
    enemy/orc.cpp
    enemy/skeleton.cpp
    enemy/skull.cpp
    enemy/vampire.cpp
    projectile/projectile.cpp
    npc/npc.cpp
    trap/trap.cpp

    position.cpp

    entity_id_generator.cpp


    PUBLIC
    # .h files
    entity.h
    player/appearance.h
    player/player.h
    player/vitals.h
    player/wallet.h
    player/movement.h
    animal/animal.h
    collision_checker.h
    enemy/enemy.h
    enemy/enemy_attack.h
    enemy/orc.h
    enemy/skeleton.h
    enemy/skull.h
    enemy/target_view.h
    enemy/vampire.h
    npc/catalog_entry.h
    npc/npc.h
    projectile/projectile.h
    rectangle.h
    trap/trap.h

    position.h

    entity_id_generator.h

    )
