@echo off
REM Скрипт для запуска нескольких клиентов одновременно
REM Добавляет необходимые пути к DLL в PATH перед запуском

echo ========================================
echo Multiple Chat Clients Launcher
echo ========================================
echo.

setlocal

REM ========================================================================
REM НАСТРОЙКА ПУТЕЙ - измените эти пути под вашу систему
REM ========================================================================
set QT_BIN=D:\Apps\Qt\6.10.1\mingw_64\bin
set MINGW_BIN=D:\Apps\JetBrains\CLion2025.2\bin\mingw\bin
set VCPKG_BIN=D:\CourseWork\Program\cmake-build-debug\vcpkg_installed\x64-mingw-dynamic\bin
set BIN_DIR=D:\CourseWork\Program\cmake-build-debug\bin
set CLIENT_EXE=chat_client_qt.exe

REM ========================================================================
REM Проверка наличия путей
REM ========================================================================
echo Checking DLL paths...
if exist "%QT_BIN%" (
    echo [OK] Qt DLL path found: %QT_BIN%
) else (
    echo [WARNING] Qt DLL path not found: %QT_BIN%
)

if exist "%MINGW_BIN%" (
    echo [OK] MinGW DLL path found: %MINGW_BIN%
) else (
    echo [WARNING] MinGW DLL path not found: %MINGW_BIN%
)

if exist "%VCPKG_BIN%" (
    echo [OK] vcpkg DLL path found: %VCPKG_BIN%
) else (
    echo [INFO] vcpkg DLL path not found (may not be needed)
)

REM Формируем новый PATH построчно для избежания синтаксических ошибок
set NEW_PATH=%QT_BIN%
set NEW_PATH=%NEW_PATH%;%MINGW_BIN%
if exist "%VCPKG_BIN%" (
    set NEW_PATH=%NEW_PATH%;%VCPKG_BIN%
)

echo.
echo Checking for client executable...
if not exist "%BIN_DIR%\%CLIENT_EXE%" (
    echo [ERROR] Client executable not found: %BIN_DIR%\%CLIENT_EXE%
    echo Please build the project first.
    pause
    exit /b 1
) else (
    echo [OK] Client executable found: %BIN_DIR%\%CLIENT_EXE%
)

echo.
echo ========================================
echo Starting multiple chat clients...
echo ========================================
echo.

REM Запускаем клиентов с обновленным PATH
pushd "%BIN_DIR%"

echo [1/3] Launching Chat Client 1...
set PATH=%NEW_PATH%;%PATH%
start "" "%CLIENT_EXE%"
timeout /t 2 /nobreak >nul

echo [2/3] Launching Chat Client 2...
set PATH=%NEW_PATH%;%PATH%
start "" "%CLIENT_EXE%"
timeout /t 2 /nobreak >nul

echo [3/3] Launching Chat Client 3...
set PATH=%NEW_PATH%;%PATH%
start "" "%CLIENT_EXE%"
timeout /t 2 /nobreak >nul

popd

echo.
echo All clients started!
echo You can now login with different users in each window.
pause

endlocal
