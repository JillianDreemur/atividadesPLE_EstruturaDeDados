@echo off
chcp 65001 >nul
cd /d "%~dp0"

if not exist build\ArvoreProdutos.exe (
    call compilar.bat
    if errorlevel 1 exit /b 1
)

title Arvore de Produtos (BST) - servidor C++
build\ArvoreProdutos.exe
