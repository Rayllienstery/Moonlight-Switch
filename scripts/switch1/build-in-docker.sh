#!/usr/bin/env bash
# Runs inside devkitpro/devkita64. Builds Switch 1 Moonlight.nro.
set -euo pipefail

cd /src
export DEVKITPRO="${DEVKITPRO:-/opt/devkitpro}"
export PATH="$DEVKITPRO/devkitA64/bin:$DEVKITPRO/tools/bin:$PATH"

JOBS="${JOBS:-$(nproc)}"
BUILD_DIR="${BUILD_DIR:-build/switch}"

# CI omits bundled fonts on Switch 1 (system shared fonts are used).
# Do NOT delete host files permanently — move aside and restore after build.
FONT_BACKUP=""
if [[ -d ./resources/font ]]; then
  FONT_BACKUP="$(mktemp -d /tmp/moonlight-font-XXXXXX)"
  mv ./resources/font "$FONT_BACKUP/font"
fi
restore_fonts() {
  if [[ -n "${FONT_BACKUP}" && -d "${FONT_BACKUP}/font" ]]; then
    rm -rf ./resources/font
    mv "${FONT_BACKUP}/font" ./resources/font
    rmdir "${FONT_BACKUP}" 2>/dev/null || true
  fi
}
trap restore_fonts EXIT

dkp-pacman --noconfirm -R switch-enet || true

# First configure sometimes fails on missing deps; second pass is the real one.
cmake -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release -DPLATFORM_SWITCH=ON -DUSE_DEKO3D=ON || true
cmake -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release -DPLATFORM_SWITCH=ON -DUSE_DEKO3D=ON
make -C "$BUILD_DIR" Moonlight.nro -j"$JOBS"

cp -f "$BUILD_DIR/Moonlight.nro" "$BUILD_DIR/Moonlight-Switch.nro"
cp -f "$BUILD_DIR/Moonlight.nro" "$BUILD_DIR/Moon-Stock.nro"

ls -lh "$BUILD_DIR/Moonlight.nro" "$BUILD_DIR/Moonlight-Switch.nro" "$BUILD_DIR/Moon-Stock.nro"
sha256sum "$BUILD_DIR/Moonlight.nro"
