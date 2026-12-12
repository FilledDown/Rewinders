@echo off
rem Compiles the game into Rewinders.exe. Needs Visual Studio 2022 with C++.
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "%~dp0"
set "OUT=%TEMP%\rewinders-build"
set "EXE=%~1"
if "%EXE%"=="" set "EXE=..\Rewinders.exe"
if not exist "%OUT%" mkdir "%OUT%"
rc /nologo /fo "%OUT%\app.res" app.rc || exit /b 1
cl /nologo /O2 /MT /W0 /DSTB_VORBIS_NO_STDIO /c stb_vorbis.c /Fo"%OUT%\stb_vorbis.obj" || exit /b 1
cl /nologo /O2 /MT /W0 /c dr_mp3.c /Fo"%OUT%\dr_mp3.obj" || exit /b 1
cl /nologo /O2 /MT /W0 /c stb_image.c /Fo"%OUT%\stb_image.obj" || exit /b 1
cl /nologo /std:c++20 /O2 /fp:fast /MT /W3 /EHsc /utf-8 /DUNICODE /D_UNICODE main.cpp "%OUT%\stb_vorbis.obj" "%OUT%\dr_mp3.obj" "%OUT%\stb_image.obj" "%OUT%\app.res" /Fo"%OUT%\\" /Fe"%EXE%" /link /SUBSYSTEM:WINDOWS /IMPLIB:"%OUT%\Rewinders.lib" opengl32.lib user32.lib gdi32.lib winmm.lib shell32.lib ws2_32.lib comdlg32.lib || exit /b 1
echo Built %EXE%
