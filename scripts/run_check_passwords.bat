@echo off
REM Скрипт для запуска check_passwords с правильными путями к DLL

setlocal

REM Пути к DLL
set QT_BIN=D:\Apps\Qt\6.10.1\mingw_64\bin
set MINGW_BIN=D:\Apps\JetBrains\CLion2025.2\bin\mingw\bin
set VCPKG_BIN=D:\CourseWork\Program\cmake-build-debug\vcpkg_installed\x64-mingw-dynamic\bin
set BIN_DIR=D:\CourseWork\Program\cmake-build-debug\bin

REM Формируем новый PATH
set NEW_PATH=%QT_BIN%
set NEW_PATH=%NEW_PATH%;%MINGW_BIN%
if exist "%VCPKG_BIN%" (
    set NEW_PATH=%NEW_PATH%;%VCPKG_BIN%
)

REM Запускаем утилиту с обновленным PATH
pushd "%BIN_DIR%"
set PATH=%NEW_PATH%;%PATH%
check_passwords.exe %*
popd

endlocal

