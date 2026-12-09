@echo off

IF "%VCPKG_ROOT%" == "" (
    ECHO VCPKG_ROOT is not set. Point it at your vcpkg checkout and try again.
    PAUSE
    EXIT /B 1
)

cmake -DCMAKE_BUILD_TYPE=Debug ^
    -DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%/scripts/buildsystems/vcpkg.cmake ^
    -S "%~dp0." -B "%~dp0build"

IF NOT "%ERRORLEVEL%" == "0" (
    ECHO An error occurred in the previous command!
    PAUSE
    EXIT /B %ERRORLEVEL%
)
