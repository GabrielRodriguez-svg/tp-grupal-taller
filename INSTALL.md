# Instalación

Esta guía explica cómo instalar y ejecutar el juego (cliente y servidor) en Ubuntu con el instalador del repositorio.

## Requisitos

- Ubuntu con acceso a `sudo` (el instalador usa `apt` para bajar las dependencias).
- Conexión a internet la primera vez.
- Unos minutos de compilación: el instalador compila el proyecto completo.

## Instalar

Desde la raíz del repositorio:

```bash
./install.sh
```

El script hace, en orden:

1. Instala con `apt` las dependencias necesarias para compilar (Qt, SDL2 y sus extensiones, entre otras).
2. Compila el proyecto en modo Release dentro de `build-installer/`.
3. Corre los tests. Si alguno falla, la instalación se corta.
4. Instala en `~/.local` (no necesita permisos de administrador para esto):

| Qué | Dónde |
|---|---|
| Ejecutables `taller_client` y `taller_server` | `~/.local/bin` |
| Mapas, imágenes y manifiesto de tilesets | `~/.local/share/taller` |
| Configuración del servidor (`config.toml`) | `~/.config/taller` |

Se puede reinstalar las veces que haga falta: antes de copiar, el instalador borra `maps`, `assets`, `client` y `common` de `~/.local/share/taller`, así no quedan mapas o imágenes de versiones anteriores.

### Que `~/.local/bin` esté en el PATH

Si al escribir `taller_client` la terminal responde `command not found`, falta agregar la carpeta al `PATH`:

```bash
echo 'export PATH="$HOME/.local/bin:$PATH"' >> ~/.bashrc
source ~/.bashrc
```

## Ejecutar

El servidor y el cliente se corren **en terminales separadas**.

**Terminal 1: servidor**

```bash
taller_server 8080
```

El servidor tiene que quedar **en primer plano**: lee la entrada estándar para saber cuándo cerrarse. Para detenerlo, escribí `q` y Enter. No lo lances con `&` ni lo mandes al fondo: el sistema lo suspende apenas alguien crea una partida y el cliente queda esperando.

**Terminal 2: cliente**

```bash
taller_client
```

En el lobby ingresá el host y el puerto del servidor (`localhost` y `8080` si corre en la misma máquina), después creá una partida o unite a una existente.

Se pueden abrir varios clientes contra el mismo servidor, uno por jugador.

## Partidas guardadas

El servidor guarda las partidas en una carpeta `saves/` **relativa al directorio desde el que se lanzó**. Para encontrarlas siempre en el mismo lugar, lanzá el servidor siempre desde la misma carpeta.

## Desinstalar

```bash
rm ~/.local/bin/taller_client ~/.local/bin/taller_server
rm -r ~/.local/share/taller ~/.config/taller
```
