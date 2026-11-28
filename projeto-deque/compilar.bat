@echo off
rem Compila deque_tarefas.cpp com o compilador do Visual Studio (MSVC).
setlocal
cd /d "%~dp0"

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "VSDIR="
for /f "usebackq delims=" %%i in (`call "%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
if not defined VSDIR (
    echo Compilador MSVC nao encontrado.
    exit /b 1
)

call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
cl /nologo /EHsc /utf-8 /W4 /Zi /Fe:deque_tarefas.exe deque_tarefas.cpp
exit /b %ERRORLEVEL%
