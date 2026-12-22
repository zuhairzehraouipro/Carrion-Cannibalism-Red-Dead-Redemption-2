@echo off
setlocal
cd /d "%~dp0"
if not defined VSCMD_VER call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd ..\bin
cl /nologo /std:c++17 /EHsc /utf-8 /permissive- /W4 /WX /Od /MT ..\src\Tests.cpp /Fe:Quick.exe /link /STACK:8388608 || exit /b 1
Quick.exe || exit /b 1
