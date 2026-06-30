#!/usr/bin/env bash
# Build a self-contained AppImage using linuxdeploy + linuxdeploy-plugin-qt
# Run from the repo root after a Release build:
#   mkdir build && cd build && cmake .. -DCMAKE_BUILD_TYPE=Release && make -j$(nproc)
#   ../packaging/appimage/build-appimage.sh

set -euo pipefail

VERSION="${APP_VERSION:-1.0.0}"
BUILD_DIR="${1:-build}"
APPDIR="${BUILD_DIR}/AppDir"

echo "==> Fetching linuxdeploy tools..."
TOOLS_DIR="${BUILD_DIR}/tools"
mkdir -p "${TOOLS_DIR}"
curl -sSfL -o "${TOOLS_DIR}/linuxdeploy" \
  "https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-x86_64.AppImage"
curl -sSfL -o "${TOOLS_DIR}/linuxdeploy-plugin-qt" \
  "https://github.com/linuxdeploy/linuxdeploy-plugin-qt/releases/download/continuous/linuxdeploy-plugin-qt-x86_64.AppImage"
chmod +x "${TOOLS_DIR}/linuxdeploy" "${TOOLS_DIR}/linuxdeploy-plugin-qt"

echo "==> Staging AppDir..."
DESTDIR="${APPDIR}" cmake --install "${BUILD_DIR}"

echo "==> Bundling Qt dependencies..."
export QMAKE="${QMAKE:-qmake6}"
export OUTPUT="RcloneCommander-${VERSION}-x86_64.AppImage"
export VERSION

"${TOOLS_DIR}/linuxdeploy" \
  --appdir "${APPDIR}" \
  --plugin qt \
  --output appimage \
  --desktop-file "${APPDIR}/usr/share/applications/rclone-commander.desktop" \
  --icon-file    "packaging/icons/256x256/rclone-commander.png"

echo "==> AppImage built: ${OUTPUT}"
