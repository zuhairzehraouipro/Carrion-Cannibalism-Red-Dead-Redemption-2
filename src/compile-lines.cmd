@echo off
setlocal
cd /d "%~dp0.."
if not exist bin mkdir bin
"%SystemRoot%\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /target:exe /r:Microsoft.CSharp.dll /optimize+ /out:bin\RenderLines.exe src\RenderLines.cs || exit /b 1
