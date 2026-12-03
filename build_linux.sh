#!/bin/bash
set -e

ROOT="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="${ROOT}/build/linux_x64"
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
cmake --build "${BUILD_DIR}" --config "${CONFIG}" -j$(nproc)

echo ""
echo "[Done] Output directory: ${ROOT}/output"
echo "       plugin_center, duilib.so, resources/"
echo "       plugins/PluginA.so, plugins/PluginB.so"