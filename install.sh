#!/bin/bash
# Instalador del TP: dependencias -> compilación -> tests -> instalación en ~/.local
set -e

cd "$(dirname "$0")"

BUILD_DIR="build-installer"
PREFIX="$HOME/.local"

echo "== 1/4 Instalando dependencias =="
sudo apt-get update
sudo apt-get install -y \
    build-essential cmake git pkg-config ca-certificates \
    qt6-base-dev libgl1-mesa-dev \
    libsdl2-dev libsdl2-image-dev libsdl2-ttf-dev libsdl2-mixer-dev \
    libopus-dev libopusfile-dev libxmp-dev libfluidsynth-dev fluidsynth \
    libwavpack1 libwavpack-dev libfreetype-dev wavpack \
    libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxss-dev \
    libxkbcommon-dev libwayland-dev libasound2-dev libpulse-dev libdrm-dev libgbm-dev

echo "== 2/4 Compilando =="
cmake -S . -B "$BUILD_DIR" \
    -DCMAKE_BUILD_TYPE=Release \
    -DTALLER_TESTS=ON -DTALLER_CLIENT=ON -DTALLER_EDITOR=ON \
    -DTALLER_INSTALLED=ON \
    -DCMAKE_INSTALL_PREFIX="$PREFIX"
cmake --build "$BUILD_DIR" -j"$(nproc)"

echo "== 3/4 Corriendo tests =="
"./$BUILD_DIR/taller_tests"

echo "== 4/4 Instalando =="
# cmake --install copia encima pero nunca borra: se limpia lo que dejo una
# instalacion anterior para que no queden mapas ni imagenes que ya no existen
DATA_DIR="$PREFIX/share/taller"
for carpeta in maps assets client common; do
    rm -rf "${DATA_DIR:?}/$carpeta"
done
cmake --install "$BUILD_DIR" --component taller

echo "Listo. Binarios en $PREFIX/bin (taller_client, taller_server, taller_editor)."
