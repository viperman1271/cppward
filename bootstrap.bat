@echo off

IF "%VCPKG_ROOT%" == "" (
    ECHO VCPKG_ROOT is not set. Point it at your vcpkg checkout and try again.
    PAUSE
    EXIT /B 1
)

REM Git LFS is not needed to build yet, so a missing install only warns.
git lfs version >NUL 2>&1
IF NOT "%ERRORLEVEL%" == "0" (
    ECHO WARNING: Git LFS is not installed. Binary files in this repository will be pointer files.
    ECHO          Install it from https://git-lfs.com/, then run: git lfs install ^&^& git lfs pull
)

cmake -DCMAKE_BUILD_TYPE=Debug ^
    -DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%/scripts/buildsystems/vcpkg.cmake ^
    -S "%~dp0." -B "%~dp0build"

IF NOT "%ERRORLEVEL%" == "0" (
    ECHO An error occurred in the previous command!
    PAUSE
    EXIT /B %ERRORLEVEL%
)
