@echo off
setlocal

set MSVC_ROOT=C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.50.35717
set WINSDK=C:\Program Files (x86)\Windows Kits\10
set WINSDK_VER=10.0.26100.0
set CMAKE=C:\Qt\Tools\CMake_64\bin\cmake.exe
set NINJA=C:\Qt\Tools\Ninja\ninja.exe

set INCLUDE=%MSVC_ROOT%\include;%WINSDK%\Include\%WINSDK_VER%\ucrt;%WINSDK%\Include\%WINSDK_VER%\um;%WINSDK%\Include\%WINSDK_VER%\shared;%WINSDK%\Include\%WINSDK_VER%\winrt
set LIB=%MSVC_ROOT%\lib\x64;%WINSDK%\Lib\%WINSDK_VER%\ucrt\x64;%WINSDK%\Lib\%WINSDK_VER%\um\x64
set PATH=%MSVC_ROOT%\bin\Hostx64\x64;%WINSDK%\bin\%WINSDK_VER%\x64;C:\Program Files\Git\cmd;%PATH%

if not exist build mkdir build
cd /d %~dp0build

echo === Configuring ===
"%CMAKE%" .. -G Ninja ^
    -DCMAKE_MAKE_PROGRAM="%NINJA%" ^
    -DCMAKE_C_COMPILER="%MSVC_ROOT%\bin\Hostx64\x64\cl.exe" ^
    -DCMAKE_CXX_COMPILER="%MSVC_ROOT%\bin\Hostx64\x64\cl.exe" ^
    -DCMAKE_RC_COMPILER="%WINSDK%\bin\%WINSDK_VER%\x64\rc.exe" ^
    -DCMAKE_MT="%WINSDK%\bin\%WINSDK_VER%\x64\mt.exe" ^
    -DCMAKE_BUILD_TYPE=Release ^
    -Wno-dev --log-level=WARNING

if %ERRORLEVEL% NEQ 0 (
    echo CMake configuration failed!
    exit /b 1
)

echo === Building ===
"%CMAKE%" --build . --config Release

if %ERRORLEVEL% NEQ 0 (
    echo Build failed!
    exit /b 1
)

echo === Done! ===
echo Run: build\MyPersonalKalender.exe
