@echo off
rem Compila a versao de console e a versao com interface grafica (MSVC).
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
cl /nologo /EHsc /utf-8 /W4 /Fo"%TEMP%\\" /Fe:deque_tarefas.exe deque_tarefas.cpp
if errorlevel 1 exit /b 1
cl /nologo /EHsc /utf-8 /W4 /Fo"%TEMP%\\" /Fe:deque_interface.exe deque_interface.cpp
exit /b %ERRORLEVEL%
