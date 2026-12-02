# Protocolo de comunicación

Documentación del protocolo binario entre cliente y servidor.

## 1. Convenciones generales

-   La comunicación utiliza mensajes binarios.
-   Cada mensaje comienza con un `opcode` de 1 byte, salvo las
    respuestas del lobby, que comienzan directamente con un `status`
    cuando así se indica.
-   Todos los enteros de más de 1 byte se transmiten en **big-endian**.
-   Los strings se transmiten como `size + bytes`: primero un `uint16`
    con la cantidad de bytes y luego el contenido, sin terminador nulo.
-   Los campos se serializan en el orden indicado. No hay separadores
    entre campos.
-   Los tamaños indicados son tamaños en bytes.

### 1.1 Rangos de opcodes

  -----------------------------------------------------------------------
  Rango                   Dirección               Uso
  ----------------------- ----------------------- -----------------------
  `0x01 - 0x0F`           Cliente → Servidor      Lobby (sincrónico,
                                                  request/response)

  `0x10 - 0x3F`           Cliente → Servidor      Game (comandos del
                                                  jugador)

  `0x80 - 0xBF`           Servidor → Cliente      Game (estado del mundo
                                                  y respuestas)
  -----------------------------------------------------------------------

## 2. Tipos de datos

### 2.1 Tipos generales

  ------------------------------------------------------------------------
  Tipo                                        Tamaño Descripción
  --------------------- ---------------------------- ---------------------
  `u8`                                        1 byte Entero sin signo de 8
                                                     bits

  `u16`                                      2 bytes Entero sin signo de
                                                     16 bits

  `u32`                                      4 bytes Entero sin signo de
                                                     32 bits

  `size_*`                                   2 bytes Longitud en bytes del
                                                     string siguiente

  `string`                            `size_*` bytes Texto sin terminador
                                                     nulo

  `count`                              Según mensaje Cantidad de elementos
                                                     de una lista

  `bool`                                      1 byte `0 = false`,
                                                     `1 = true`

  `tile_x`, `tile_y`                2 bytes cada uno Coordenadas enteras
                                                     de un tile dentro de
                                                     una subzona

  `entity_id`                                2 bytes ID de una entidad,
                                                     único dentro de la
                                                     partida

  `direction`                                 1 byte Dirección de
                                                     movimiento

  `Item` / `SlotInfo`                        4 bytes Información de un
                                                     ítem y su cantidad
  ------------------------------------------------------------------------

Las coordenadas de posición de entidades (`pos_x`, `pos_y`) también se
transmiten como `u16`, pero representan posiciones escaladas, no
coordenadas de tile. El servidor aplica `POSITION_SCALE` y redondea el
resultado antes de serializarlo.

### 2.2 Appearance

La apariencia se serializa en **11 bytes**, en este orden:

  Campo                   Tamaño Descripción
  --------------------- -------- ----------------------------------
  `hair`                       1 ID del pelo (`0 = ninguno`)
  `hair_color.red`             1 Componente rojo
  `hair_color.green`           1 Componente verde
  `hair_color.blue`            1 Componente azul
  `accessory`                  1 ID del accesorio (`0 = ninguno`)
  `hat`                        1 ID del sombrero (`0 = ninguno`)
  `pants`                      1 ID del pantalón
  `pants_color.red`            1 Componente rojo
  `pants_color.green`          1 Componente verde
  `pants_color.blue`           1 Componente azul
  `shirt`                      1 ID de la remera

> Los IDs válidos dependen de los enums de apariencia compartidos por
> cliente y servidor.

------------------------------------------------------------------------

# 3. Protocolo Lobby

El protocolo del lobby es sincrónico: el cliente envía una operación y
espera su respuesta antes de continuar con la siguiente operación del
lobby.

## 3.1 Operaciones

    Opcode Operación
  -------- ---------------
    `0x01` `JOIN_GAME`
    `0x02` `RESUME_GAME`
    `0x03` `LIST_GAMES`
    `0x04` `LIST_MAPS`
    `0x05` `CREATE_GAME`
    `0x06` `CHECK_CODE`

## 3.2 Status

  -------------------------------------------------------------------------------
                         Valor Nombre                       Operaciones que lo
                                                            utilizan
  ---------------------------- ---------------------------- ---------------------
                        `0x00` `SUCCESS`                    Todas

                        `0x01` `INVALID_CODE`               `JOIN_GAME`,
                                                            `CHECK_CODE`

                        `0x02` `GAME_FULL`                  `JOIN_GAME`

                        `0x03` `NAME_TAKEN`                 `JOIN_GAME`

                        `0x04` `GAME_NOT_FOUND`             `RESUME_GAME`

                        `0x05` `PLAYER_NOT_FOUND`           `RESUME_GAME`

                        `0x06` `PLAYER_ALREADY_CONNECTED`   `RESUME_GAME`

                        `0x07` `MAP_NOT_FOUND`              `CREATE_GAME`

                        `0x08` `INVALID_DATA`               `JOIN_GAME`,
                                                            `RESUME_GAME`,
                                                            `CREATE_GAME`

                        `0x09` `INVALID_OPERATION`          Valor reservado para
                                                            operaciones no
                                                            reconocidas

                        `0x0A` `VALID_CODE`                 `CHECK_CODE`
  -------------------------------------------------------------------------------

## 3.3 Mensajes

### JOIN_GAME

**Request**

``` text
<opcode: u8>
<size_code: u16><game_code>
<size_name: u16><character_name>
<Appearance: 11 bytes>
```

**Response**

-   Si `status == SUCCESS`:

``` text
<status: u8><game_id: u16>
```

-   En caso contrario:

``` text
<status: u8>
```

### RESUME_GAME

**Request**

``` text
<opcode: u8><game_id: u16>
<size_name: u16><character_name>
```

**Response**

``` text
<status: u8>
```

### LIST_GAMES

**Request**

``` text
<opcode: u8>
```

**Response**

``` text
<count: u16>
<game_id: u16>
<active_players: u8>
<max_players: u8>
<size_game_name: u16><game_name>
<multiplayer: u8>
```

El bloque de datos se repite `count` veces. `multiplayer` vale `0` o
`1`.

### LIST_MAPS

**Request**

``` text
<opcode: u8>
```

**Response**

``` text
<count: u16>
<map_id: u8>
<size_map_name: u16><map_name>
```

El bloque de datos se repite `count` veces.

### CREATE_GAME

**Request**

``` text
<opcode: u8>
<size_game_name: u16><game_name>
<size_char_name: u16><character_name>
<map_id: u8>
<Appearance: 11 bytes>
```

**Response**

-   Si `status == SUCCESS`:

``` text
<status: u8><game_id: u16>
```

El cliente debe guardar el `game_id` para poder reanudar la partida
posteriormente.

-   En caso contrario:

``` text
<status: u8>
```

### CHECK_CODE

**Request**

``` text
<opcode: u8>
<size_code: u16><code>
```

**Response**

``` text
<status: u8>
```

El status será `INVALID_CODE` o `VALID_CODE`.

------------------------------------------------------------------------

# 4. Protocolo Game

Una vez dentro de una partida, el cliente puede enviar comandos y el
servidor comunica cambios de estado mediante mensajes independientes.

## 4.1 Enums y valores

### Direction

    Valor Nombre
  ------- ---------
      `0` `NONE`
      `1` `UP`
      `2` `DOWN`
      `3` `LEFT`
      `4` `RIGHT`

### Entity kind y subtype

  -------------------------------------------------------------------------
  Kind                                         Valor Subtype
  --------------------- ---------------------------- ----------------------
  `PLAYER`                                       `0` `0`

  `ANIMAL`                                       `1` `0 = vaca`,
                                                     `1 = gallina`

  `NPC`                                          `2` `0 = Marnie`,
                                                     `1 = Clint`,
                                                     `2 = Pierre`,
                                                     `3 = Robin`

  `ENEMY`                                        `3` `0 = esqueleto`,
                                                     `1 = orco`,
                                                     `2 = vampira`,
                                                     `3 = vampiro`,
                                                     `4 = calavera azul`,
                                                     `5 = calavera verde`

  `PROJECTILE`                                   `4` `0 = llama azul`,
                                                     `1 = llama verde`

  `TRAP`                                         `5` `0 = pinches`,
                                                     `1 = lanzallamas`

  `DROPPED_ITEM`                                 `6` `0`
  -------------------------------------------------------------------------

### Entity state

    Valor Nombre          Notas
  ------- --------------- -----------------------------------------
      `0` `IDLE`          
      `1` `WALKING`       
      `2` `USING_TOOL`    
      `3` `ATTACKING`     En una trampa significa que está activa
      `4` `HURT`          
      `5` `SLEEPING`      
      `6` `UNCONSCIOUS`   
      `7` `DEAD`          

### Entity flags

Los flags se transmiten como un byte. Cada bit representa una condición:

    Bit Nombre          Descripción
  ----- --------------- --------------------------------------
      0 `NONE`          Sin flags activos
      1 `HAS_PRODUCT`   El animal tiene un producto listo
      2 `FRENZY`        El enemigo está en estado de frenesí

### Razón de ENTITY_REMOVED

    Valor Nombre           Cuándo se utiliza
  ------- ---------------- --------------------------------
      `0` `LEFT_ZONE`      La entidad cambió de zona
      `1` `DIED`           La entidad murió
      `2` `DISCONNECTED`   El jugador se desconectó
      `3` `COLLECTED`      Un ítem del suelo fue recogido
      `4` `SOLD`           Un animal fue vendido

> `COLLECTED` y `SOLD` quedan sujetos a revisión.

## 4.2 Item / SlotInfo

Un `Item` o `SlotInfo` ocupa 4 bytes:

  Campo           Tamaño Descripción
  ------------- -------- -------------------------------------
  `item_type`     1 byte Tipo de ítem
  `subtype`       1 byte Subtipo, dependiente de `item_type`
  `quality`       1 byte Calidad
  `amount`        1 byte Cantidad

### item_type

    Valor Nombre
  ------- ------------------
      `0` `NONE`
      `1` `TOOL`
      `2` `CROP`
      `3` `SEED`
      `4` `ORE`
      `5` `ANIMAL_PRODUCT`
      `6` `DECORATION`
      `7` `CHEST`

El valor de `subtype` depende de `item_type` y se define en los enums
correspondientes del servidor. Por ejemplo: `item_type = 1` (`TOOL`) y
`subtype = 1` (`PICKAXE`).

### quality

    Valor Calidad
  ------- -----------
      `0` Base
      `1` Bueno
      `2` Excelente
      `3` Increíble
      `4` Perfecta

`amount` admite valores de `0` a `50`. Un slot vacío se representa con
`item_type = 0` y `amount = 0`. Para herramientas, `amount` no se
utiliza.

## 4.3 TileRuntimeInfo

`TileRuntimeInfo` ocupa 8 bytes:

  Campo               Tamaño Descripción
  ---------------- --------- ----------------------------
  `tile_x`           2 bytes Coordenada X del tile
  `tile_y`           2 bytes Coordenada Y del tile
  `content_type`      1 byte Tipo de contenido dinámico
  `sub_type`          1 byte Subtipo del contenido
  `grow_state`        1 byte Fase de crecimiento
  `flags`             1 byte Estado dinámico del tile

### content_type

    Valor Nombre
  ------- --------------
      `0` `NONE`
      `1` `PLANT`
      `2` `DECORATION`
      `3` `ORE`
      `4` `CHEST`

### sub_type

Para `PLANT`:

    Valor Planta
  ------- -------------------
      `0` Frutilla
      `1` Cebolla de verdeo
      `2` Papa
      `3` Calabaza

Para `ORE`:

    Valor Mineral
  ------- -------------
      `0` Carbón
      `1` Lapislázuli
      `2` Plata
      `3` Oro

### grow_state

Para plantas representa la fase actual, desde `1` hasta la última fase.
Vale `0` cuando el contenido no es una planta.

### flags

    Bit Nombre               Descripción
  ----- -------------------- -------------------------
      0 `NONE`               Sin flags activos
      1 `TILLED`             Tierra arada
      2 `WATERED`            Tierra regada
      3 `NEEDS_WATER`        La planta necesita agua
      4 `READY_TO_HARVEST`   Lista para cosechar

------------------------------------------------------------------------

# 5. Cliente → Servidor: operaciones de juego

## 5.1 Operaciones

    Opcode Operación
  -------- ----------------------------
    `0x10` `MOVE`
    `0x11` `USE_ITEM`
    `0x12` `INTERACT_TILE`
    `0x13` `INTERACT_ENTITY`
    `0x14` `SWAP_SLOTS`
    `0x15` `CHEST_TRANSFER`
    `0x16` `SEND_CHAT`
    `0x17` `GIVE_GIFT`
    `0x18` `ANSWER_GIFT`
    `0x19` `DAY_OK`
    `0x1A` `DONATE_ITEM`
    `0x1B` `DONATE_COINS`
    `0x1C` `WORLD_MAP`
    `0x1D` `REQUEST_MULTIPLAYER_CODE`
    `0x1E` `LEAVE_GAME`

## 5.2 Mensajes

### MOVE

``` text
<opcode: u8><direction: u8>
```

El mensaje representa una **intención de movimiento**, no una posición.

-   El cliente envía una dirección cuando cambia la tecla de movimiento.
-   Mientras se mantiene la tecla, el servidor actualiza el movimiento
    en cada tick según esa dirección.
-   Cuando se suelta la tecla, el cliente envía `direction = NONE`.
-   Si cambia de dirección, envía la nueva dirección.

Por ejemplo, al presionar `D` o `→`, se envía `RIGHT`. Al soltar la
tecla, se envía `NONE`.

### USE_ITEM

``` text
<opcode: u8><slot: u8><tile_x: u16><tile_y: u16>
```

`slot` es el índice del inventario, dentro del rango
`[0, slot_count - 1]`. Las coordenadas identifican el tile objetivo.

Se utiliza para herramientas, semillas y comida. Si el ítem es una
herramienta que lanza un efecto (por ejemplo, un arma), el servidor
determina la dirección del efecto.

### INTERACT_TILE

``` text
<opcode: u8><tile_x: u16><tile_y: u16>
```

Interacción sin utilizar un ítem sobre un tile. Puede utilizarse para
cosechar, abrir un cofre, usar una cama o atravesar una puerta.

### INTERACT_ENTITY

``` text
<opcode: u8><entity_id: u16>
```

Permite interactuar con una entidad, por ejemplo:

-   Hablar con un NPC.
-   Ordeñar o recolectar el producto de un animal.
-   Recoger un ítem del suelo.

### SWAP_SLOTS

``` text
<opcode: u8><slot_a: u8><slot_b: u8>
```

Intercambia dos slots del inventario.

### CHEST_TRANSFER

``` text
<opcode: u8>
<tile_x: u16><tile_y: u16>
<direction_flag: u8><slot: u8><amount: u8>
```

`direction_flag`:

-   `0`: del inventario al cofre.
-   `1`: del cofre al inventario.

`slot` identifica el slot de origen.

### SEND_CHAT

El mensaje se interpreta según `kind`.

Para `BROADCAST`, `CHEAT` y otros tipos que no requieren destinatario:

``` text
<opcode: u8><kind: u8><size_text: u16><text>
```

Para `PRIVATE` y `NPC_COMMAND`:

``` text
<opcode: u8><kind: u8>
<size_recipient: u16><recipient>
<size_text: u16><text>
```

Valores de `kind`:

  ------------------------------------------------------------------------
                         Valor Nombre                Descripción
  ---------------------------- --------------------- ---------------------
                           `0` `BROADCAST`           Mensaje para todos

                           `1` `PRIVATE`             Mensaje privado

                           `2` `NPC_COMMAND`         Comando dirigido al
                                                     último NPC con el que
                                                     se interactuó

                           `4` `CHEAT`               Comando de cheat
  ------------------------------------------------------------------------

En los mensajes privados, `recipient` identifica al destinatario. En los
comandos de NPC, el servidor utiliza el nombre/dato de destinatario
recibido según el DTO y procesa el texto como comando.

Un `NPC_COMMAND` puede contener, por ejemplo, `/comprar vacas 2`. Si el
jugador no tiene un NPC objetivo válido (no interactuó previamente con
uno), el servidor responde con `ACTION_RESULT` y status `NO_TARGET`.

Un `CHEAT` puede contener comandos como `/vida 100` o `/monedas 200`.

### GIVE_GIFT

``` text
<opcode: u8><slot: u8><amount: u16><entity_id: u16>
```

Envía una oferta de regalo al jugador identificado por `entity_id`.

### ANSWER_GIFT

``` text
<opcode: u8><gift_id: u16><accept: u8>
```

`accept`:

-   `0`: rechazar.
-   `1`: aceptar.

### DAY_OK

``` text
<opcode: u8>
```

Confirma que el cliente vio el fin del día.

### DONATE_ITEM

``` text
<opcode: u8><slot: u8><amount: u8>
```

Dona ítems al centro comunitario.

### DONATE_COINS

``` text
<opcode: u8><amount: u32>
```

Dona dinero al centro comunitario.

### WORLD_MAP

``` text
<opcode: u8><subscribe: u8>
```

Permite suscribirse o cancelar la suscripción a las actualizaciones de
jugadores en el mapa del mundo.

-   `1`: empezar a recibir `PLAYERS_ON_MAP`.
-   `0`: dejar de recibir `PLAYERS_ON_MAP`.

Por ejemplo, el cliente envía `subscribe = 1` al abrir el mapa y
`subscribe = 0` al cerrarlo.

### REQUEST_MULTIPLAYER_CODE

``` text
<opcode: u8>
```

Solicita el código de multijugador. El servidor responde con
`MULTIPLAYER_CODE`.

### LEAVE_GAME

``` text
<opcode: u8>
```

Desconecta al jugador de la partida y lo devuelve al lobby.

------------------------------------------------------------------------

# 6. Servidor → Cliente: operaciones de juego

## 6.1 Operaciones

    Opcode Operación
  -------- --------------------
    `0x80` `WELCOME`
    `0x81` `ZONE_INFO`
    `0x82` `ZONE_STATE`
    `0x83` `TILES_CHANGED`
    `0x84` `ENTITY_ADDED`
    `0x85` `ENTITY_REMOVED`
    `0x86` `SNAPSHOT`
    `0x87` `SELF_STATS`
    `0x88` `INVENTORY`
    `0x89` `CHEST_CONTENT`
    `0x8A` `CLOCK`
    `0x8B` `DAY_ENDED`
    `0x8C` `DAY_OK_PROGRESS`
    `0x8D` `DAY_STARTED`
    `0x8E` `CHAT_MESSAGE`
    `0x8F` `GIFT_OFFER`
    `0x90` `GIFT_RESULT`
    `0x91` `ACTION_RESULT`
    `0x92` `PLAYERS_ON_MAP`
    `0x93` `CENTER_STATE`
    `0x94` `GAME_COMPLETED`
    `0x95` `MULTIPLAYER_CODE`
    `0x96` `WORLD_MAP`

## 6.2 Orden de mensajes al entrar a una partida

Al ingresar a una partida, el servidor envía los siguientes mensajes, en
este orden:

``` text
WELCOME
ZONE_INFO
ZONE_STATE
ENTITY_ADDED × N
SELF_STATS
INVENTORY
CLOCK
CENTER_STATE
WORLD_MAP
```

La secuencia `ENTITY_ADDED` incluye al propio jugador.

Estos mensajes se envían antes del primer `SNAPSHOT`. El servidor no
comienza a enviar snapshots a un jugador hasta completar esta secuencia
de inicialización.

## 6.3 Mapa y estado de tiles

### WELCOME

``` text
<opcode: u8><entity_id: u16>
```

Es el primer mensaje de la fase de juego. `entity_id` identifica al
propio jugador, para que el cliente pueda reconocer cuál de las
entidades es la suya.

### ZONE_INFO

``` text
<opcode: u8>
<zone_type: u8><subzone: u8>
<width: u16><height: u16>
<layer_count: u8>
```

Por cada layer:

``` text
<layer_type: uint8_t>
<tile_id: uint32_t> × (width * height)
```

Los tiles se serializan en orden por filas: el índice de un tile es
`y * width + x`.

La información estática de la subzona se envía al entrar a ella. Cada ID
de tile ocupa **4 bytes** en la implementación actual.

### ZONE_STATE

``` text
<opcode: u8><count: u16>
<TileRuntimeInfo> × count
```

Contiene los tiles con contenido dinámico (plantas, decoraciones,
minerales y cofres) y su estado. Se envía una vez después de
`ZONE_INFO`.

### TILES_CHANGED

``` text
<opcode: u8><count: u16>
<TileRuntimeInfo> × count
```

Tiene el mismo formato que `ZONE_STATE`. Se envía a los jugadores de la
zona cuando cambia el contenido dinámico de uno o más tiles, por ejemplo
al arar, plantar, regar, cosechar o al producirse el crecimiento al
pasar el día.

### WORLD_MAP

``` text
<opcode: u8><zone_count: u8>
```

Por cada zona:

``` text
<zone_type: u8><subzone_count: u8>
```

Por cada subzona:

``` text
<subzone: u8>
<width: u16><height: u16>
<layer_count: u8>
```

Por cada layer:

``` text
<layer_type: uint8_t>
<tile_id: uint32_t> × (width * height)
```

El mapa del mundo contiene información estática básica de las zonas y
subzonas. No incluye el estado dinámico de los tiles.

El cliente puede conservar esta información para dibujar el mapa sin
tener que solicitarla nuevamente. Al suscribirse mediante `WORLD_MAP`,
el servidor envía `PLAYERS_ON_MAP` para informar dónde se encuentran los
jugadores.

> En la implementación actual, `WORLD_MAP` reutiliza el formato de
> layers de `ZONE_INFO`: cada ID de tile ocupa 4 bytes.

## 6.4 Entidades

### ENTITY_ADDED

``` text
<opcode: u8>
<entity_id: u16>
<kind: u8><subtype: u8>
<pos_x: u16><pos_y: u16>
<direction: u8><state: u8><flags: u8>
<extras según kind>
```

Campos adicionales:

-   `PLAYER`:

``` text
<size_name: u16><name>
<Appearance: 11 bytes>
```

-   `DROPPED_ITEM`:

``` text
<item_type: u8><subtype: u8><quality: u8><amount: u8>
```

Los demás kinds no incluyen campos adicionales.

### ENTITY_REMOVED

``` text
<opcode: u8><entity_id: u16><reason: u8>
```

`reason` utiliza los valores definidos en la tabla [Razón de
ENTITY_REMOVED](#razón-de-entity_removed).

### SNAPSHOT

``` text
<opcode: u8><count: u16>
```

Por cada entidad de la zona:

``` text
<entity_id: u16>
<pos_x: u16><pos_y: u16>
<direction: u8><state: u8><flags: u8>
```

El snapshot contiene el estado de movimiento de las entidades de la
zona. No vuelve a enviar los datos adicionales de `ENTITY_ADDED`.

## 6.5 Estado del jugador e inventarios

### SELF_STATS

``` text
<opcode: u8>
<health: u16><max_health: u16>
<energy: u16><max_energy: u16>
<coins: u32>
```

### INVENTORY

``` text
<opcode: u8><slot_count: u8>
<SlotInfo> × slot_count
```

Se envía el inventario completo cada vez que cambia. Puede contener 9 o
30 slots, según el tamaño actual del inventario. Cada slot ocupa 4
bytes.

### CHEST_CONTENT

``` text
<opcode: u8>
<tile_x: u16><tile_y: u16>
<slot_count: u8>
<SlotInfo> × slot_count
```

Contiene el contenido del cofre ubicado en las coordenadas indicadas.

### CLOCK

``` text
<opcode: u8><day: u16><minutes: u16>
```

`minutes` representa los minutos transcurridos desde las 06:00. Su rango
es `[0, 1199]`; el día termina a las 02:00.

## 6.6 Día

### DAY_ENDED

``` text
<opcode: u8><reason: u8>
```

`reason`:

    Valor Motivo
  ------- --------------------------------------------
      `0` Se terminó el tiempo del reloj
      `1` Todos los jugadores quedaron inconscientes

### DAY_OK_PROGRESS

``` text
<opcode: u8><confirmed: u8><total: u8>
```

Indica cuántos jugadores confirmaron que están listos para avanzar al
siguiente día y cuántos jugadores hay en total.

### DAY_STARTED

``` text
<opcode: u8><day: u16>
```

Informa el número del día que acaba de comenzar.

## 6.7 Mensajes sociales

### CHAT_MESSAGE

``` text
<opcode: u8><kind: u8>
<size_sender: u16><sender>
<size_text: u16><text>
```

Valores de `kind`:

    Valor Nombre
  ------- -------------
      `0` `BROADCAST`
      `1` `PRIVATE`
      `2` `NPC`
      `3` `SYSTEM`

Los mensajes broadcast y privados también se envían de vuelta al jugador
que los mandó.

### GIFT_OFFER

``` text
<opcode: u8>
<gift_id: u16>
<size_from: u16><from>
<SlotInfo: 4 bytes>
```

Representa una oferta de regalo recibida.

### GIFT_RESULT

``` text
<opcode: u8><gift_id: u16><result: u8>
```

`result`:

    Valor Resultado
  ------- -----------
      `0` Aceptado
      `1` Rechazado
      `2` Expirado

## 6.8 Centro comunitario y mapa del mundo

### PLAYERS_ON_MAP

``` text
<opcode: u8><count: u8>
```

Por cada jugador:

``` text
<entity_id: u16>
<size_name: u16><name>
<zone_type: u8><subzone: u8>
<pos_x: u16><pos_y: u16>
```

Se envía mientras el cliente esté suscripto mediante `WORLD_MAP`.

### CENTER_STATE

``` text
<opcode: u8><set_count: u8>
```

Por cada set:

``` text
<set_id: u8><completed: u8>
```

Valores de `set_id`:

    Valor Set
  ------- --------------------
      `0` Cultivos
      `1` Metales
      `2` Productos animales
      `3` Pelea
      `4` Dinero

`completed` vale `0` o `1`.

### GAME_COMPLETED

``` text
<opcode: u8>
```

Indica que la partida fue completada.

### MULTIPLAYER_CODE

``` text
<opcode: u8><size_code: u16><code>
```

Envía el código de multijugador solicitado por el cliente.

## 6.9 Errores de acciones

### ACTION_RESULT

``` text
<opcode: u8><failed_opcode: u8><status: u8>
```

Se envía cuando una acción del cliente falla.

-   `failed_opcode` identifica la operación del cliente que produjo el
    error.
-   `status` indica el motivo del fallo.

Las acciones exitosas no generan un `ACTION_RESULT`: su resultado se
refleja mediante los mensajes de actualización de estado
correspondientes.

### Status de ACTION_RESULT

  ------------------------------------------------------------------------
                         Valor Nombre                Significado
  ---------------------------- --------------------- ---------------------
                        `0x01` `INVALID_SLOT`        El slot no existe o
                                                     está vacío

                        `0x02` `INVALID_TARGET`      El tile o la entidad
                                                     no existe o no es
                                                     válido para la acción

                        `0x03` `TOO_FAR`             El objetivo está
                                                     fuera de alcance

                        `0x04` `NOT_ENOUGH_ENERGY`   No alcanza la energía

                        `0x05` `INVENTORY_FULL`      No hay lugar en el
                                                     inventario

                        `0x06` `NOT_ENOUGH_COINS`    No alcanza el dinero

                        `0x07` `NOT_ALLOWED_HERE`    La acción no se
                                                     permite en esta zona

                        `0x08` `NOT_READY`           Todavía no está listo
                                                     el cultivo o producto
                                                     del animal

                        `0x09` `NO_TARGET`           El comando necesita
                                                     un NPC con el que ya
                                                     se haya interactuado

                        `0x0A` `UNCONSCIOUS`         El jugador está
                                                     inconsciente
  ------------------------------------------------------------------------