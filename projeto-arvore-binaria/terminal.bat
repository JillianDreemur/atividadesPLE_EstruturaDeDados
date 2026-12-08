@echo off
cd /d "%~dp0"

set "GPP=g++"
where g++ >nul 2>nul
if errorlevel 1 set "GPP=%LOCALAPPDATA%\Microsoft\WinGet\Links\g++.exe"

if not exist build mkdir build
if not exist build\ArvoreTerminal.exe (
    echo Compilando versao de terminal...
    "%GPP%" -std=c++17 -O2 -Wall -Wextra -static -o build\ArvoreTerminal.exe src\terminal.cpp src\ArvoreBST.cpp
    if errorlevel 1 (
        echo [ERRO] Falha na compilacao.
        pause
        exit /b 1
    )
)

title Arvore de Produtos (BST) - teste no terminal
build\ArvoreTerminal.exe
pause
