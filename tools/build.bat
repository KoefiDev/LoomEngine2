@echo off
rem Builds film.exe into build\. Needs only Visual Studio.
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -prerelease -products * -property installationPath`) do set VS=%%i
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul
if not exist "%~dp0..\build\tools" mkdir "%~dp0..\build\tools"
cl /nologo /std:c++20 /O2 /fp:precise /EHsc /D_CRT_SECURE_NO_WARNINGS "%~dp0film.cpp" /Fo"%~dp0..\build\tools\\" /Fe"%~dp0..\build\tools\film.exe"
