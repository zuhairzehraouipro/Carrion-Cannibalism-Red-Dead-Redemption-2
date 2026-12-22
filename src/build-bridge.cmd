@echo off
setlocal
cd /d "%~dp0"
if not defined RDR2_GAME if not "%~1"=="" set "RDR2_GAME=%~1"
if not exist "%RDR2_GAME%\ScriptHookRDRNetAPI.dll" (
    echo Set RDR2_GAME to the directory containing ScriptHookRDRNetAPI.dll 2.2
    exit /b 1
)
if not exist ..\RDR2\scripts mkdir ..\RDR2\scripts
if not exist ..\bin mkdir ..\bin
set "tool=%SystemRoot%\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
"%tool%" /nologo /target:exe /define:CHECK /optimize+ /out:..\bin\BridgeTests.exe CarrionBridge.cs BridgeTests.cs || exit /b 1
..\bin\BridgeTests.exe "%CBA_TEST_NET%" || exit /b 1
"%tool%" /nologo /target:library /platform:x64 /optimize+ /warnaserror+ "/r:%RDR2_GAME%\ScriptHookRDRNetAPI.dll" /out:..\RDR2\scripts\CarrionBridge.dll CarrionBridge.cs || exit /b 1
exit /b 0
