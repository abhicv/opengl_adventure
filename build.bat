@echo off
set lflags= SDL2.lib SDL2main.lib Shell32.lib opengl32.lib glew32.lib Shcore.lib

set glew_include= /I..\GLEW\include\GL
set sdl2_inlcude= /I..\SDL2\include\SDL2
set main_include= /I..\src
set ui_src= /I..\UI

if not exist bin mkdir bin
pushd bin

if "%1"=="" (
    echo Usage: %0 ^<source_filename_without_extension^>
    popd
    exit /b
)

if /i "%1"=="clean" (
    echo Cleaning build artifacts...
    del /q *.exe
    del /q *.obj
    del /q *.pdb
    echo Done.
    goto :eof
)

if exist %1.exe del %1.exe

cl /Zi /nologo ..\src\%1.c %ui_src% %main_include% %sdl2_inlcude% %glew_include% /link /out:%1.exe /subsystem:console /incremental:no /LIBPATH:..\SDL2\lib\x64 /LIBPATH:..\GLEW\lib %lflags%

if exist %1.exe %1.exe

popd bin
