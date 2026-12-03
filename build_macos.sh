#!/bin/bash
set -e

ROOT="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="${ROOT}/build/macos_x64"
CONFIG="${1:-Debug}"

if [ "$2" == "Clean" ]; then
    echo "[Clean] Removing ${BUILD_DIR}"
    rm -rf "${BUILD_DIR}"
fi

echo ""
echo "[1/2] Generating project: ${BUILD_DIR}"
echo "      Config: ${CONFIG}"
cmake -S "${ROOT}" -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE="${CONFIG}"

echo ""
echo "[2/2] Building ${CONFIG} ..."
cmake --build "${BUILD_DIR}" --config "${CONFIG}" -j$(sysctl -n hw.ncpu)

echo ""
echo "[Done] Output directory: ${ROOT}/output"
echo "       plugin_center, duilib.dylib, resources/"
echo "       plugins/PluginA.dylib, plugins/PluginB.dylib"