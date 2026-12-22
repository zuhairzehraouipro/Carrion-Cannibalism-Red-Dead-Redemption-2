@echo off
setlocal
cd /d "%~dp0"
if not exist ..\bin mkdir ..\bin
if not exist ..\RDR2 mkdir ..\RDR2
if not defined VSCMD_VER call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
set "opts=/nologo /std:c++17 /EHsc /utf-8 /permissive- /W4 /WX /O2 /MT"
if defined RDR2_GAME call build-bridge.cmd || exit /b 1
cd ..\bin
lib /nologo /def:..\src\Hook.def /machine:x64 /out:Hook.lib || exit /b 1
rc /nologo /foversion.res ..\src\version.rc || exit /b 1
cl %opts% /LD ..\src\Cannibalism.cpp version.res Hook.lib User32.lib version.lib /link /OUT:Cannibalism.asi /INCREMENTAL:NO /WX || exit /b 1
dumpbin /nologo /imports Cannibalism.asi > imports.txt || exit /b 1
if exist ..\src\Tests.cpp (
  cl %opts% ..\src\Tests.cpp /link /STACK:8388608 || exit /b 1
  Tests.exe || exit /b 1
  cl %opts% ..\src\VoiceTests.cpp || exit /b 1
  VoiceTests.exe || exit /b 1
)
if not exist smoke mkdir smoke
if not exist smoke\lml\Cannibalism\languages mkdir smoke\lml\Cannibalism\languages
copy /y ..\RDR2\lml\Cannibalism\languages\*.dat smoke\lml\Cannibalism\languages\ >nul || exit /b 1
copy /y ..\RDR2\Cannibalism.ini smoke\Cannibalism.ini >nul || exit /b 1
copy /y Cannibalism.asi smoke\Cannibalism.asi >nul || exit /b 1
pushd smoke
cl %opts% /LD ..\..\src\hook_stub.cpp /link /OUT:ScriptHookRDR2.dll /IMPLIB:ScriptHookRDR2.lib /WX || exit /b 1
cl %opts% ..\..\src\Smoke.cpp ScriptHookRDR2.lib /link /WX || exit /b 1
Smoke.exe || exit /b 1
popd
copy /y Cannibalism.asi ..\RDR2\Cannibalism.asi >nul || exit /b 1
