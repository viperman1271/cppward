#!/usr/bin/env bash

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

if [ -z "$VCPKG_ROOT" ]; then
    echo "VCPKG_ROOT is not set. Point it at your vcpkg checkout and try again."
    exit 1
fi

cmake -DCMAKE_BUILD_TYPE=Debug \
    -DCMAKE_TOOLCHAIN_FILE="$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" \
    -S "$SCRIPT_DIR" -B "$SCRIPT_DIR/build"

if [ $? -ne 0 ]; then
    echo "An error occurred in the previous command!"
    read -p "Press [Enter] key to continue..."
    exit 1
fi
