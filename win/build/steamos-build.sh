#!/bin/bash
# Build Nuvio Native Legacy and its AppImage ON the Steam Deck (SteamOS).
#
# Run it from this repository folder, in Desktop Mode, in Konsole:
#     bash build/steamos-build.sh
#
# It needs the read-only filesystem turned off (SteamOS resets it on every
# update, so this is temporary) and the packages listed below. The AppImage
# ends in ~/Nuvio-Native-Legacy-x86_64.AppImage and does NOT need any of this
# to keep working after you turn the read-only mode back on.
set -euo pipefail
cd "$(dirname "$0")/.."

echo "== 1/6 read-only off"
sudo steamos-readonly disable

echo "== 2/6 pacman keys (SteamOS ships an empty keyring)"
sudo pacman-key --init
sudo pacman-key --populate archlinux holo

echo "== 3/6 packages"
sudo pacman -S --needed --noconfirm \
  base-devel cmake git sdl2 sdl2_image sdl2_ttf libglvnd curl mpv patchelf fuse2

echo "== 4/6 build"
cmake -S . -B build/linux -DCMAKE_BUILD_TYPE=Release
cmake --build build/linux -j"$(nproc)"

echo "== 5/6 package"
bash build/make-appimage.sh --no-build

echo "== 6/6 read-only back on"
sudo steamos-readonly enable

echo
echo "Pronto. AppImage: $HOME/Nuvio-Native-Legacy-x86_64.AppImage"
echo "Rode com:  ~/Nuvio-Native-Legacy-x86_64.AppImage"
echo "Adicionar addons:  ~/.local/share/nuvio-native-legacy/addons.txt (ou ./add-addons.sh)"

# ---------------------------------------------------------------- header fix
# Se o build parar com "fatal error: ALGUM/header.h: No such file or directory",
# NAO reinstale pacotes do sistema: copie o header que falta para include/ no
# repositorio. O CMakeLists ja poe include/ no caminho de busca.
#
#   exemplo: falta KHR/khrplatform.h
#     mkdir -p include/KHR
#     cp /usr/include/KHR/khrplatform.h include/KHR/    # se existir no sistema
#     # ou baixe de https://github.com/KhronosGroup/EGL-Registry (api/KHR/)
#
# Se o header vier de um pacote, instale so o pacote de headers com
# `sudo pacman -S --needed <pacote>-dev` quando existir; caso contrario use
# include/ para nao mexer no sistema.
