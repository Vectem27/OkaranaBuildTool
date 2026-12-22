@echo off
setlocal
cd /d "%~dp0" || exit /b 1

if "%~1"=="-c" (
    echo Cleaning project...
    if exist "Build" rmdir /s /q "Build"
    if exist "Build" exit /b 1
    exit /b 0
)

:build_type
echo Compilation type: 1. Debug  2. Release  3. RelWithDebInfo  4. MinSizeRel
set "BUILD_CHOICE="
set /p "BUILD_CHOICE=Default [1]: "
if not defined BUILD_CHOICE set "BUILD_CHOICE=1"
if "%BUILD_CHOICE%"=="1" (set "BUILD_TYPE=Debug") else if "%BUILD_CHOICE%"=="2" (set "BUILD_TYPE=Release") else if "%BUILD_CHOICE%"=="3" (set "BUILD_TYPE=RelWithDebInfo") else if "%BUILD_CHOICE%"=="4" (set "BUILD_TYPE=MinSizeRel") else (
    echo Invalid choice.
    goto build_type
)

:command_display
set "DISPLAY_CHOICE="
set /p "DISPLAY_CHOICE=Compile with OBT command display? [y/N]: "
if not defined DISPLAY_CHOICE set "DISPLAY_CHOICE=n"
if /i "%DISPLAY_CHOICE%"=="y" (set "COMMANDS_PRINT=ON") else if /i "%DISPLAY_CHOICE%"=="n" (set "COMMANDS_PRINT=OFF") else (
    echo Invalid choice.
    goto command_display
)

:architecture
echo Target architecture: 1. Native  2. x86_64  3. ARM64
set "ARCH_CHOICE="
set /p "ARCH_CHOICE=Default [1]: "
if not defined ARCH_CHOICE set "ARCH_CHOICE=1"
if "%ARCH_CHOICE%"=="1" goto environment
if "%ARCH_CHOICE%"=="2" (set "TARGET_ARCH=x86_64") else if "%ARCH_CHOICE%"=="3" (set "TARGET_ARCH=arm64") else (
    echo Invalid choice.
    goto architecture
)

:environment
echo Target environment: 1. Native  2. MSVC  3. GNU
set "ENV_CHOICE="
set /p "ENV_CHOICE=Default [1]: "
if not defined ENV_CHOICE set "ENV_CHOICE=1"
if "%ENV_CHOICE%"=="1" if "%ARCH_CHOICE%"=="1" goto native
if "%ENV_CHOICE%"=="1" (
    echo Select MSVC or GNU for an explicitly selected architecture.
    goto environment
)
if not "%ENV_CHOICE%"=="2" if not "%ENV_CHOICE%"=="3" (
    echo Invalid choice.
    goto environment
)
if "%ARCH_CHOICE%"=="1" call :detect_native_arch
if not defined TARGET_ARCH (
    echo Unsupported native architecture; select x86_64 or ARM64.
    exit /b 1
)
if "%ENV_CHOICE%"=="2" goto msvc
goto gnu

:detect_native_arch
if /i "%PROCESSOR_ARCHITEW6432%"=="AMD64" set "TARGET_ARCH=x86_64"
if /i "%PROCESSOR_ARCHITEW6432%"=="ARM64" set "TARGET_ARCH=arm64"
if defined TARGET_ARCH exit /b
if /i "%PROCESSOR_ARCHITECTURE%"=="AMD64" set "TARGET_ARCH=x86_64"
if /i "%PROCESSOR_ARCHITECTURE%"=="ARM64" set "TARGET_ARCH=arm64"
exit /b

:native
echo Compiling project: %BUILD_TYPE%...
cmake -S . -B Build -DCMAKE_BUILD_TYPE=%BUILD_TYPE% -DENABLE_COMMANDS_PRINT=%COMMANDS_PRINT% || exit /b 1
cmake --build Build --config %BUILD_TYPE% || exit /b 1
exit /b 0

:msvc
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
    echo Visual Studio Installer was not found. Install Visual Studio with C++ tools. 1>&2
    exit /b 1
)
set "VS_VERSION="
for /f "tokens=1 delims=." %%V in ('"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationVersion') do set "VS_VERSION=%%V"
set "GENERATOR="
if "%VS_VERSION%"=="18" set "GENERATOR=Visual Studio 18 2026"
if "%VS_VERSION%"=="17" set "GENERATOR=Visual Studio 17 2022"
if "%VS_VERSION%"=="16" set "GENERATOR=Visual Studio 16 2019"
if not defined GENERATOR (
    echo No supported Visual Studio installation with C++ tools was found. 1>&2
    exit /b 1
)
if "%TARGET_ARCH%"=="x86_64" (set "VS_ARCH=x64") else (set "VS_ARCH=ARM64")
set "BUILD_DIR=Build\targets\windows-%TARGET_ARCH%-msvc"
echo Compiling project: %BUILD_TYPE%...
cmake -S . -B "%BUILD_DIR%" -G "%GENERATOR%" -A %VS_ARCH% -DCMAKE_BUILD_TYPE=%BUILD_TYPE% -DENABLE_COMMANDS_PRINT=%COMMANDS_PRINT% "-DOBT_OUTPUT_DIRECTORY=%CD%/Bin/windows-%TARGET_ARCH%-msvc" || exit /b 1
cmake --build "%BUILD_DIR%" --config %BUILD_TYPE% || exit /b 1
exit /b 0

:gnu
if "%TARGET_ARCH%"=="x86_64" (set "TRIPLE=x86_64-w64-mingw32") else (set "TRIPLE=aarch64-w64-mingw32")
where /q "%TRIPLE%-gcc.exe" || (
    echo Missing compiler: %TRIPLE%-gcc.exe. 1>&2
    exit /b 1
)
where /q "%TRIPLE%-g++.exe" || (
    echo Missing compiler: %TRIPLE%-g++.exe. 1>&2
    exit /b 1
)
where /q ninja.exe || (
    echo Ninja is required for GNU builds. 1>&2
    exit /b 1
)
set "BUILD_DIR=Build\targets\%TRIPLE%"
echo Compiling project: %BUILD_TYPE%...
cmake -S . -B "%BUILD_DIR%" -G Ninja -DCMAKE_BUILD_TYPE=%BUILD_TYPE% -DENABLE_COMMANDS_PRINT=%COMMANDS_PRINT% "-DCMAKE_C_COMPILER=%TRIPLE%-gcc" "-DCMAKE_CXX_COMPILER=%TRIPLE%-g++" "-DOBT_OUTPUT_DIRECTORY=%CD%/Bin/%TRIPLE%" "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON" || exit /b 1
cmake --build "%BUILD_DIR%" --config %BUILD_TYPE% || exit /b 1
exit /b 0
