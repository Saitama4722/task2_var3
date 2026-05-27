@echo off
chcp 65001 > nul
setlocal

set QT_DIR=C:\Qt\6.11.1\mingw_64
set MINGW_DIR=C:\Qt\Tools\mingw1310_64
set CMAKE_DIR=C:\Qt\Tools\CMake_64
set PROJECT_DIR=%~dp0
set BUILD_DIR=C:\temp_build\ode_solver_app_build

set PATH=%MINGW_DIR%\bin;%QT_DIR%\bin;%CMAKE_DIR%\bin;%PATH%

echo ============================================================
echo Building ode_solver_app (MinGW)
echo ============================================================
echo Qt:    %QT_DIR%
echo MinGW: %MINGW_DIR%
echo Build: %BUILD_DIR%
echo ============================================================

if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"
mkdir "%BUILD_DIR%"

REM Copy project sources to ASCII-only path to work around CMake AutoMoc issues with Cyrillic paths
xcopy /Y /Q "%PROJECT_DIR%*.cpp" "%BUILD_DIR%\src\" > nul
xcopy /Y /Q "%PROJECT_DIR%*.h"   "%BUILD_DIR%\src\" > nul
copy /Y "%PROJECT_DIR%CMakeLists.txt" "%BUILD_DIR%\src\" > nul

mkdir "%BUILD_DIR%\build"
cd /d "%BUILD_DIR%\build"

cmake -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=%QT_DIR% -DCMAKE_C_COMPILER=%MINGW_DIR%\bin\gcc.exe -DCMAKE_CXX_COMPILER=%MINGW_DIR%\bin\g++.exe -DCMAKE_MAKE_PROGRAM=%MINGW_DIR%\bin\mingw32-make.exe "%BUILD_DIR%\src"

if errorlevel 1 (
    echo [ERROR] CMake configuration failed
    exit /b 1
)

mingw32-make -j4
if errorlevel 1 (
    echo [ERROR] Build failed
    exit /b 1
)

echo.
echo ============================================================
echo Copying .exe to project root
echo ============================================================
copy /Y "%BUILD_DIR%\src\ode_solver_app.exe" "%PROJECT_DIR%ode_solver_app.exe" > nul

cd /d "%PROJECT_DIR%"

if exist "%PROJECT_DIR%ode_solver_app.exe" (
    "%QT_DIR%\bin\windeployqt.exe" --release --no-translations --no-system-d3d-compiler --no-opengl-sw "%PROJECT_DIR%ode_solver_app.exe"
    echo.
    echo ============================================================
    echo [SUCCESS] Done! File: %PROJECT_DIR%ode_solver_app.exe
    echo ============================================================
) else (
    echo [ERROR] .exe not found after build
    exit /b 1
)

endlocal
