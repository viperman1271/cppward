@echo off
SETLOCAL

REM Use VCPKG_ROOT when it points at an existing vcpkg checkout. Otherwise fall back to a
REM local clone in vcpkg\ at the repository root, cloning and bootstrapping it on first use.
SET "LOCAL_VCPKG=%~dp0vcpkg"

IF NOT "%VCPKG_ROOT%" == "" IF EXIST "%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake" GOTO :vcpkg_ready

IF NOT "%VCPKG_ROOT%" == "" (
    ECHO WARNING: VCPKG_ROOT is set to "%VCPKG_ROOT%" but no vcpkg checkout was found there.
)
ECHO Using the local vcpkg in "%LOCAL_VCPKG%".

IF EXIST "%LOCAL_VCPKG%\.git" GOTO :local_cloned
git clone https://github.com/microsoft/vcpkg.git "%LOCAL_VCPKG%"
IF ERRORLEVEL 1 GOTO :error

:local_cloned
IF EXIST "%LOCAL_VCPKG%\vcpkg.exe" GOTO :local_ready
CALL "%LOCAL_VCPKG%\bootstrap-vcpkg.bat" -disableMetrics
IF ERRORLEVEL 1 GOTO :error

:local_ready
SET "VCPKG_ROOT=%LOCAL_VCPKG%"

:vcpkg_ready
REM Git LFS is not needed to build yet, so a missing install only warns.
git lfs version >NUL 2>&1
IF ERRORLEVEL 1 (
    ECHO WARNING: Git LFS is not installed. Binary files in this repository will be pointer files.
    ECHO          Install it from https://git-lfs.com/, then run: git lfs install ^&^& git lfs pull
)

cmake -DCMAKE_BUILD_TYPE=Debug ^
    -DCMAKE_TOOLCHAIN_FILE="%VCPKG_ROOT%/scripts/buildsystems/vcpkg.cmake" ^
    -S "%~dp0." -B "%~dp0build"
IF ERRORLEVEL 1 GOTO :error

EXIT /B 0

:error
SET "EXIT_CODE=%ERRORLEVEL%"
ECHO An error occurred in the previous command!
PAUSE
EXIT /B %EXIT_CODE%
