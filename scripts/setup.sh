#!/bin/bash
# Instala dependencias de devkitPro y libmocha si faltan.
pacman -S --needed --noconfirm wiiu-dev wiiu-sdl2 wiiu-sdl2_ttf wiiu-sdl2_image || echo "[aviso] pacman no pudo instalar algun paquete"
have_mocha() { ls "$DEVKITPRO"/wut/usr/lib/libmocha.a "$DEVKITPRO"/portlibs/wiiu/lib/libmocha.a "$DEVKITPRO"/wut/lib/libmocha.a 2>/dev/null | head -1; }
if [ -z "$(have_mocha)" ]; then pacman -S --needed --noconfirm wiiu-libmocha 2>/dev/null || true; fi
if [ -z "$(have_mocha)" ]; then
  echo "[info] Compilando libmocha desde GitHub..."
  rm -rf /tmp/lm && mkdir -p /tmp/lm && cd /tmp/lm || exit 1
  curl -L -o lm.zip https://github.com/wiiu-env/libmocha/archive/refs/heads/master.zip || exit 1
  (unzip -oq lm.zip || bsdtar -xf lm.zip) || exit 1
  cd libmocha-master && make install || exit 1
fi
[ -n "$(have_mocha)" ] && echo "[ok] libmocha disponible" || { echo "[error] libmocha no disponible"; exit 1; }
