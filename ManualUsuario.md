# Manual de usuario del juego

## Introducción

Es un juego cooperativo de granja y aventuras para varios jugadores que comparten un mismo mundo: una granja, un pueblo con comerciantes, un Centro Comunitario y una mazmorra con enemigos.

El objetivo común es completar los cinco sets de donaciones del Centro Comunitario. Cuando todos están completos, el juego avisa que la partida se completó.

Una partida admite hasta 4 jugadores por defecto; el servidor puede configurarlo. La partida vive en el servidor: si te desconectás podés volver más tarde, y si no queda nadie conectado el tiempo del juego se detiene.

## Primeros pasos

Antes de jugar pasás por el lobby, donde podés ver las partidas del servidor, crear una, unirte con un código o retomar una en la que ya jugabas.

### Crear una partida

1. Desde la pantalla principal elegí partida nueva. Vas a elegir el mundo, ponerle nombre a la partida y a tu personaje.
2. Armá tu apariencia. La camisa y el pantalón son obligatorios: sin ellos el servidor rechaza el personaje por datos inválidos.
3. Quien crea la partida queda como su creador. Para convertirla en multijugador, abrí la configuración y elegí Código Multiplayer: solo el creador puede pedirlo.

### Unirte con un código

Pedile el código al creador. Ingresá el código en el menú principal. Pasás por la misma pantalla de personalización, pero sin poder personalizar la granja. Elegí un nombre de personaje, que no puede repetirse dentro de la partida, y tu apariencia. El código solo existe una vez que el creador lo pidió.

### Retomar una partida

En la pantalla principal, el botón de partidas muestra las que ya jugaste: nombre de la partida, nombre e imagen del personaje, y si es multijugador. Elegí una para cargarla; no hace falta que el creador esté conectado. Si ese personaje ya está conectado, el servidor lo rechaza. Al iniciarse, el servidor vuelve a cargar las partidas guardadas.

### Errores del lobby

| Mensaje | Qué significa |
| --- | --- |
| Nombre en uso | Ya hay un jugador con ese nombre en la partida |
| Partida llena | Se alcanzó el máximo de jugadores |
| Código inválido | El código está mal escrito o no corresponde a ninguna partida |
| Datos inválidos | Falta camisa o pantalón en la apariencia |
| Mapa no encontrado | El mapa elegido no existe en el servidor |
| Partida no encontrada | El identificador no corresponde a una partida |
| Jugador no encontrado | Ese personaje no existe en la partida que querés retomar |
| Jugador ya conectado | Ese personaje ya está en juego |

## Controles

| Control | Acción |
| --- | --- |
| W, A, S, D | Mover el personaje: arriba, izquierda, abajo y derecha |
| Teclas numéricas | Elegir el slot del inventario |
| Click izquierdo | Usar la herramienta o el objeto seleccionado |
| Click derecho | Interactuar con lo que hay bajo el cursor: un casillero (por ejemplo un cofre) o una entidad (un comerciante, un animal u otro jugador) |
| Enter | Abrir el chat |
| E | Abrir el inventario |
| M | Abrir el mapa del mundo |
| C | Ver los logros del Centro Comunitario: sets completados y donaciones |
| Esc | Pausar el juego |

El volumen se regula con rueditas, y también se puede silenciar el sonido.

## Tu personaje

- **Vida:** empieza en 100 y baja con los golpes de enemigos, los proyectiles y las trampas de la mazmorra.
- **Energía:** empieza en 100 y se gasta al usar herramientas: el pico y la pala cuestan 2, la regadera y la espada 1. Sin energía suficiente la acción falla.
- **Monedas:** empezás con entre 0 y 100, al azar, y cada jugador tiene su propia billetera. Sirven para comprar a los comerciantes y para donar al Centro Comunitario.
- **Inconsciencia:** un personaje queda inconsciente cuando se queda sin vida o sin energía, y deja de ser blanco de enemigos y trampas. Si todos los jugadores conectados quedan inconscientes, el día termina.

Completar el set de combate del Centro Comunitario mejora un 25% la vida y la energía de todos los jugadores.

Al empezar tenés las cuatro herramientas, tus monedas y una cama; todo lo demás se consigue jugando, y esos objetos iniciales no se pueden vender ni eliminar.

Según el diseño del juego, con 10% de energía o menos caminás a la mitad de velocidad, y con 20% de vida o menos sos la mitad de efectivo en combate.

## El mundo

El mundo se divide en zonas. Para pasar de una a otra pisás un casillero de salida; el juego te lleva a la zona de destino y los demás jugadores de la zona ven que aparecés o te vas.

| Zona | Qué hacés ahí |
| --- | --- |
| Casa | Colocar decoraciones. Hay una cama, pero todavía no se usa para dormir. Cada mañana despertás acá |
| Granja | Labrar, plantar, regar, cosechar, cuidar animales, colocar cofres y decoraciones |
| Pueblo | Hablar con los comerciantes Clint, Marnie, Pierre y Robin |
| Centro Comunitario | Donar objetos y monedas para completar los sets |
| Mazmorra | Combatir enemigos y esquivar trampas en salas numeradas |

Las paredes y los objetos bloquean el paso, pero los cultivos se pueden atravesar. Los comerciantes y los animales se mueven solos; los comerciantes se quedan quietos cuando te acercás.

Si abrís el mapa del mundo, el servidor te envía la posición de todos los jugadores hasta que lo cierres.

## Inventario y herramientas

Tu inventario tiene 9 casilleros (slots). Cada uno guarda un tipo de objeto con su cantidad (los del mismo tipo y calidad se apilan hasta 50 unidades), y podés intercambiar dos slots de lugar. Si no hay espacio, el servidor responde que el inventario está lleno.

| Categoría | Ejemplos |
| --- | --- |
| Herramientas | Pico, pala, espada, regadera |
| Semillas | Fresa, cebolla verde, papa, calabaza |
| Cultivos | Las mismas cuatro variedades, ya cosechadas |
| Minerales | Carbón, lapis lázuli, plata, oro |
| Productos animales | Leche, huevo |
| Decoraciones | Silla, mesa, lámpara, piano, TV y otras |
| Cofres | Para colocar en la granja |

Cada objeto tiene una calidad que multiplica su valor: base ×1, buena ×1,25, excelente ×2, increíble ×4 y perfecta ×8.

No podés tener dos veces la misma herramienta, y las herramientas no se pueden regalar.

### Usar un objeto

Elegís un slot y hacés click izquierdo sobre el casillero objetivo. El objetivo tiene que estar dentro del rango de interacción de tu personaje (1,5 casilleros); si no, la acción falla por estar demasiado lejos. Usar herramientas gasta energía.

| Herramienta | Energía | Uso |
| --- | --- | --- |
| Pala | 2 | Arar la tierra para poder plantar |
| Regadera | 1 | Regar las plantas |
| Pico | 2 | Picar minerales: carbón, lapis lázuli, plata y oro |
| Espada | 1 | Atacar en la dirección en que mira el personaje, a 1,25 casilleros de alcance y con 5 de daño base |

## La granja

### Cultivos

1. **Labrar:** usá la pala; solo se puede en tierra cultivable de la granja. Si el casillero ya estaba labrado, la acción responde que todavía no está lista.
2. **Plantar:** poné una semilla en tierra labrada y libre. Variedades: fresa, cebolla verde, papa y calabaza. Las semillas se compran a Pierre; que se puedan plantar todavía no se probó.
3. **Regar:** usá la regadera sobre una planta. Las plantas crecen con el paso del tiempo del día.
4. **Cosechar:** solo cuando la planta está lista. Al cosechar interviene el azar.

Cada acción tiene que hacerse dentro del rango de interacción y sobre un casillero válido.

### Animales

La granja arranca con 1 vaca y 1 gallina, y admite hasta 5 vacas y 10 gallinas. Para recolectar, hacé click derecho sobre un animal que tenga producto: obtenés leche o huevos, siempre que te entren en el inventario. Si el animal no tiene producto, la acción responde que todavía no está listo. Las vacas vuelven a producir cada 2 días y las gallinas cada día. Cada recolección da 1 unidad. Podés comprar más animales a Marnie.

### Decoraciones

Se colocan en la granja y en la casa, en casilleros libres de estructuras y objetos. Hay sillas, mesas, sillones, bibliotecas, cómodas, macetas, lámparas, alfombras, chimenea, piano, TV y repisas. Esta función todavía no se probó.

### Cofres

Solo se colocan en la granja, se compran a Robin y tienen 30 casilleros. Para abrir uno, hacé click derecho sobre su casillero estando cerca. Podés mover objetos entre el cofre y tu inventario indicando el slot y la cantidad. Si el destino no tiene espacio, la transferencia se cancela y el objeto vuelve a su lugar.

## El pueblo y los comerciantes

En el pueblo viven cuatro comerciantes: Clint, Marnie, Pierre y Robin. Caminan por el pueblo y se detienen cuando te acercás. El catálogo de Robin cambia cada día y muestra 7 productos.

Para comerciar, acercate al comerciante, interactuá con él (click derecho) y enviale un comando por el chat. Con `/consultar_catalogo` ves lo que ofrece. Si estás lejos, o el nombre no corresponde a un comerciante, el servidor te lo avisa.

**Marnie** vende vacas y gallinas. Las paga con tus monedas y los animales aparecen en tu granja. Los precios salen de la configuración del servidor, y las ofertas se renuevan con cada día nuevo.

| Respuesta | Cuándo aparece |
| --- | --- |
| Compraste N producto por X | La compra se hizo; X es lo que pagaste |
| Vendiste N producto por X | La venta se hizo; X es lo que ganaste |
| No te alcanza para comprar este producto | Faltan monedas |
| No te alcanza para comprar este animal | Faltan monedas para el animal de Marnie |
| No conozco ese producto | El nombre no existe |
| No vendo ese producto | El comerciante no lo vende |
| No compro ese producto | El comerciante no lo compra |
| No tenés tantos para vender | Pediste vender más de lo que tenés |
| No tenés lugar en el inventario | Inventario lleno |
| Marnie sólo vende vacas y gallinas | Le pediste otro producto a Marnie |
| No hay espacio disponible o se alcanzó el límite de animales | (Respuesta de la granja llena) |
| La granja está llena de esa especie | Se alcanzó el límite de esa especie |
| No entendí lo que pediste | El comando está mal escrito |
| No estás cerca de ese comerciante | Acercate más a su posición |
| No sé con quién estás hablando | El nombre del comerciante no existe |

Cada comerciante tiene un catálogo que cambia con el día, y podés comprarle y venderle objetos. Estos son los comandos:

| Comando | Qué hace |
| --- | --- |
| `/consultar_catalogo` | Muestra el catálogo del comerciante |
| `/comprar producto [cantidad]` | Compra el producto |
| `/vender producto [cantidad]` | Vende el producto |

La cantidad es un número entero positivo y vale 1 si no la indicás. Escribí el producto como figura en el catálogo. Un comando mal escrito responde que no se entendió lo que pediste.

| Comerciante | Te vende | Te compra |
| --- | --- | --- |
| Pierre | Semillas | Cultivos y productos animales |
| Robin | Decoraciones y cofres | Nada |
| Clint | Nada | Minerales |
| Marnie | Vacas y gallinas | Nada |

### Precios base

Son los valores por defecto del servidor, que se pueden cambiar en la configuración. Según el comerciante, el precio es el que te cobra al venderte el objeto o el que te paga al comprártelo. El valor final depende de la calidad del objeto.

| Categoría | Precios en monedas |
| --- | --- |
| Semillas | Fresa 10, cebolla verde 5, papa 8, calabaza 20 |
| Cultivos | Fresa 25, cebolla verde 12, papa 18, calabaza 50 |
| Minerales | Carbón 10, lapis lázuli 40, plata 50, oro 80 |
| Productos animales | Leche 30, huevo 3 |
| Animales | Vaca 80, gallina 20 |
| Decoraciones | Silla 20, mesa chica 30, mesa 60, sillón 80, biblioteca 120, cómoda 90, maceta 15, lámpara 25, alfombra chica 40, alfombra grande 100, chimenea 150, piano 200, TV 180, repisa 35 |
| Cofre | 50 |

## Centro Comunitario

El Centro Comunitario tiene cinco sets de donaciones, y completarlos todos es el objetivo del juego. El progreso es compartido: lo que dona uno cuenta para todos, y cada vez que cambia el estado el servidor se lo informa a todos los jugadores.

| Set | Qué hay que donar o lograr | Recompensa |
| --- | --- | --- |
| Cultivos | 3 de cada cultivo: fresa, cebolla verde, papa y calabaza | Todos reciben 5 semillas de cada variedad. Si tu inventario está lleno, se entregan cuando haya lugar |
| Metales | 10 de carbón, 7 de lapis lázuli, 5 de plata y 3 de oro | Todos reciben 500 monedas |
| Animales | 5 leches y 10 huevos | La granja recibe 1 vaca y 2 gallinas. Si no hay lugar, todos reciben monedas equivalentes al precio |
| Combate | Derrotar 4 orcos y 2 vampiros, despejar 3 salas de esqueletos y sobrevivir a un encuentro con una calavera | Suben los máximos de vida y energía de todos |
| Dinero | Donar 10.000 monedas | Se activa una recompensa en el mercado |

### Cómo donar

- Tenés que estar dentro del Centro Comunitario; en otra zona la donación no está permitida.
- **Objetos:** elegís el slot y la cantidad. Solo se aceptan los objetos que el set necesita, y la cantidad se ajusta a lo que falta.
- **Monedas:** se acepta hasta lo que falta para completar el set, y nunca más de las que tenés.

Cuando los cinco sets están completos, todos los jugadores reciben el aviso de juego completado.

## La mazmorra

La mazmorra tiene 9 niveles, cada uno una sala numerada. Cada sala tiene sus propios enemigos y trampas, y solo la ven los jugadores que están adentro.

- **Enemigos:** esqueletos, orcos, vampiros (macho y hembra) y calaveras. Los de cuerpo a cuerpo te persiguen y atacan de cerca; las calaveras lanzan proyectiles desde hasta 4 casilleros.
- **Trampas:** los pinchos y los lanzallamas se activan a intervalos y te hieren si estás dentro del área.
- **Vampiros:** vienen de a pares. Si uno muere, el otro entra en frenesí y duplica su habilidad. Si un jugador queda con el 20% de vida o menos a menos de 3 casilleros, se ensangrientan.
- **Revivir:** los esqueletos reviven a los 10 segundos y los vampiros a los 5.
- **Minerales:** cada nivel tiene 4 vetas y un cofre abandonado. Se pican con el pico: carbón en 1 golpe, lapis lázuli en 2, plata en 3 y oro en 4. El oro aparece desde el nivel 4.
- **Botín:** los orcos dejan plata con un 20% de probabilidad, y los enemigos pueden dejar oro con un 20%.
- **Set de combate:** derrotar enemigos suma al set de combate del Centro Comunitario.

Cuando atacás o recibís daño, tu personaje queda inmóvil un instante: 0,5 segundos al atacar y 0,4 al recibir un golpe.

| Enemigo | Vida | Daño |
| --- | --- | --- |
| Esqueleto | 30 | 5 |
| Orco | 60 | 10 |
| Vampira | 80 | 10 |
| Vampiro | 80 | 15 |
| Calavera azul | — | 10 |
| Calavera verde | — | 20, con proyectil más lento |

| Trampa | Daño | Activa | Inactiva |
| --- | --- | --- | --- |
| Pinchos | 10 | 1 s | 3 s |
| Lanzallamas | 15 | 2 s | 4 s |

Un jugador inconsciente deja de ser blanco de los enemigos. Cuando el último jugador sale de una sala, o se desconecta, la sala se reinicia y los enemigos vuelven.

## El ciclo de días

Con la velocidad por defecto (media), un día dura 14 minutos reales y equivale a 1200 minutos de juego. El reloj corre solo mientras hay jugadores conectados. Con el tiempo crecen las plantas.

El día termina de dos maneras: se acaba el reloj, o todos los jugadores conectados quedan inconscientes. Al terminar, todos ven el aviso de fin de día.

Para empezar el día siguiente, cada jugador tiene que confirmar con OK. El juego muestra cuántos confirmaron sobre el total, y arranca el nuevo día cuando confirman todos. Si alguien se desconecta, deja de contarse.

Al amanecer:

- Todos aparecen en la casa.
- Las plantas y los animales avanzan un día.
- Las ofertas del mercado se renuevan.
- La partida se guarda automáticamente.

Se guardan el día, el código de invitación, el progreso del Centro Comunitario, el estado de la granja y, por jugador: apariencia, monedas, vida, energía, ubicación e inventario.

## Jugar con otros

### Chat

- **Público:** lo ven todos los jugadores de la partida. Abrí el chat con Enter, escribí tu mensaje (por ejemplo, "hola") y enviálo.
- **Sistema:** el servidor avisa cuando alguien se une o se desconecta.
- **Comerciantes:** se escriben en el mismo chat, con comandos que empiezan con `/` (ver El pueblo y los comerciantes).

### Regalos

1. Elegí el objeto en el inventario, acercate a otro jugador de tu misma zona y hacé click sobre él.
2. El otro jugador recibe la oferta y puede aceptarla o rechazarla.
3. Si acepta, el objeto pasa a su inventario. Los dos reciben el resultado: aceptado, rechazado o vencido.

No se pueden regalar herramientas, la cama ni más cantidad de la que tenés. La oferta vence si el objeto ya no está en tu slot, y falla si el inventario del receptor está lleno; en ese caso el objeto vuelve a tu inventario.

### Desconexión

Si te desconectás, tu personaje desaparece para los demás y el servidor conserva tu progreso. Podés volver con el mismo nombre de personaje.

## Configuración y salida

La pantalla de configuración permite regular el volumen y abrir Código Multiplayer, y los cambios se aplican en el momento. El botón de salida cierra el cliente de forma ordenada y el servidor sigue funcionando. El servidor se cierra escribiendo `q` en su terminal, y al cerrarse, todos los clientes se cierran solos.

## Comandos de trucos

El juego incluye comandos de trucos que se escriben en el chat de trucos. Responden con un mensaje del sistema. Un comando mal escrito responde que es inválido y sugiere `/ayuda`. Atención: en esta versión los trucos todavía no funcionan correctamente.

| Comando | Qué hace |
| --- | --- |
| `/ayuda` | Muestra la lista de trucos |
| `/curar` | Vida al máximo |
| `/vida [n]` | Sin número, vida al máximo. Con número, fija tu vida en ese valor |
| `/recuperar_energia` | Energía al máximo |
| `/energia [n]` | Sin número, energía al máximo. Con número, fija tu energía en ese valor |
| `/mas_vida [n]` | Aumenta la vida máxima (10 si no indicás cantidad) |
| `/mas_energia [n]` | Aumenta la energía máxima (10 si no indicás cantidad) |
| `/monedas n` | Suma monedas; el número es obligatorio |
| `/item categoría nombre [cantidad]` | Agrega objetos al inventario, hasta 450 por vez; las herramientas, de a una |
| `/plantar cultivo x y` | Labra y planta en el casillero (x, y) de la granja |

Categorías de `/item`, con los nombres aceptados (también en inglés):

| Categoría | Nombres |
| --- | --- |
| semilla | fresa, cebolla, papa, calabaza |
| cultivo | los mismos cuatro nombres |
| mineral | carbon, lapis, plata, oro |
| producto | leche, huevo |
| decoracion | silla, mesa, lampara y el resto de las decoraciones, con su nombre en inglés (por ejemplo piano, tv, pot) |
| herramienta | pico, pala, espada, regadera |
| cofre | cofre |

## Mensajes de error frecuentes

El servidor responde a cada acción con uno de estos resultados. El texto que ves en pantalla depende del cliente.

| Resultado | Cuándo aparece |
| --- | --- |
| Demasiado lejos | El objetivo está fuera del rango de interacción |
| No permitido acá | La acción no se puede hacer en esta zona |
| Objetivo inválido | No hay nada utilizable en ese casillero, o el destino no sirve |
| Todavía no está listo | La planta, el animal o la tierra aún no están en el punto necesario |
| Sin energía suficiente | Te falta energía para la acción |
| Inventario lleno | No hay espacio para recibir el objeto |
| Slot inválido | El slot elegido no existe |
| Monedas insuficientes | No tenés las monedas que pide la acción |

## Limitaciones conocidas y posibles bugs

Estas funciones no están disponibles o todavía no se probaron en esta versión:

- Mensajes privados con @usuario: no están implementados; solo existe el chat público.
- La cama existe en la casa, pero no se usa para dormir.
- Las decoraciones no se probaron.
- Los comandos de trucos no funcionan correctamente.
- Hitbox representada pero con sprite corrido.
- Los triggers pueden fallar.
- Los NPC y los propios items no los tienen todos
- Sets del centro comunitario sin probar con cliente. Solo probado por tests.
- La vaca tiene sprite de gallina (punto a arreglar).
- No se comprobó que realmente sea posible cosechar plantas. Sí es posible arar, plantar y regar.

## Video promocional

[Stardew Valley (Remake) - Taller de Programación I - FIUBA](https://www.youtube.com/watch?v=Ngf5vSOtQ6c)
