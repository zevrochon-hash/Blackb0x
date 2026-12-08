#!/bin/bash
#
# Build script for Blackb0x Qt on Linux/macOS
#

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"
INSTALL_DIR="${SCRIPT_DIR}/install"
BUILD_TYPE="${1:-Release}"
GENERATOR="${2:-Ninja}"

echo "========================================"
echo "Blackb0x Qt Unix Build Script"
echo "========================================"
echo "Build Type: ${BUILD_TYPE}"
echo "Generator: ${GENERATOR}"
echo "Build Dir: ${BUILD_DIR}"

# Clean build directory if requested
if [[ "$3" == "--clean" ]]; then
    echo "Cleaning build directory..."
    rm -rf "${BUILD_DIR}"
fi

# Create build directory
mkdir -p "${BUILD_DIR}"

# Configure with CMake
echo "Configuring with CMake..."
cmake -G "${GENERATOR}" \
    -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" \
    -DCMAKE_INSTALL_PREFIX="${INSTALL_DIR}" \
    "${SCRIPT_DIR}"

# Build
echo "Building..."
cmake --build "${BUILD_DIR}" --config "${BUILD_TYPE}" --parallel

# Install if requested
if [[ "$3" == "--install" || "$4" == "--install" ]]; then
    echo "Installing..."
    cmake --install "${BUILD_DIR}" --config "${BUILD_TYPE}" --prefix "${INSTALL_DIR}"
    echo "Installed to: ${INSTALL_DIR}"
fi

# Package if requested
if [[ "$3" == "--package" || "$4" == "--package" ]]; then
    echo "Creating package..."
    cmake --build "${BUILD_DIR}" --config "${BUILD_TYPE}" --target package
    echo "Package created in: ${BUILD_DIR}"
fi

echo "========================================"
echo "Build completed successfully!"
echo "========================================"

# Show executable location
EXE_PATH="${BUILD_DIR}/src/gui/Blackb0xQt"
if [[ -f "${EXE_PATH}" ]]; then
    echo "Executable: ${EXE_PATH}"
fi
