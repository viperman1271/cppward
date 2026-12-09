#!/usr/bin/env bash

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

if [ -z "$VCPKG_ROOT" ]; then
    echo "VCPKG_ROOT is not set. Point it at your vcpkg checkout and try again."
    exit 1
fi

# Git LFS is not needed to build yet, so a missing install only warns.
if ! git lfs version > /dev/null 2>&1; then
    echo "WARNING: Git LFS is not installed. Binary files in this repository will be pointer files."
    echo "         Install it (for example: sudo apt install git-lfs), then run: git lfs install && git lfs pull"
fi

cmake -DCMAKE_BUILD_TYPE=Debug \
    -DCMAKE_TOOLCHAIN_FILE="$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" \
    -S "$SCRIPT_DIR" -B "$SCRIPT_DIR/build"

if [ $? -ne 0 ]; then
    echo "An error occurred in the previous command!"
    read -p "Press [Enter] key to continue..."
    exit 1
fi
