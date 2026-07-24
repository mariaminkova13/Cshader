@echo off
setlocal

:: ---- Paths (MSYS2 UCRT64 via: pacman -S mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-glfw) ----
set GPP=C:\msys64\ucrt64\bin\g++.exe
set INC=C:\msys64\ucrt64\include
set LIB=C:\msys64\ucrt64\lib
set PROJ=%~dp0
set OUT=%PROJ%bin\app.exe

:: Add MSYS2 bin to PATH so g++ can find its own DLLs
set PATH=C:\msys64\ucrt64\bin;%PATH%

:: ---- Check compiler ----
if not exist "%GPP%" (
    echo ERROR: g++ not found at %GPP%
    echo Install MSYS2 then run in MSYS2 UCRT64:
    echo   pacman -S mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-glfw
    pause & exit /b 1
)

:: ---- Check GLAD ----
if not exist "%PROJ%glad.c" (
    echo ERROR: glad.c not found.
    echo Download from https://glad.dav1d.de ^(OpenGL 3.3 Core^)
    echo Place glad.c here and include\glad\glad.h + include\KHR\khrplatform.h
    pause & exit /b 1
)

:: ---- Test compiler ----
echo Testing compiler...
"%GPP%" --version 2>&1
if errorlevel 1 (
    echo ERROR: g++ failed to run - may be missing runtime DLLs
    pause & exit /b 1
)

:: ---- Compile ----
echo Compiling...
"%GPP%" "%PROJ%main.cpp" "%PROJ%glad.c" ^
    -I"%INC%" ^
    -I"%PROJ%include" ^
    -L"%LIB%" ^
    -lglfw3 -lopengl32 -lgdi32 -luser32 -lshell32 ^
    -static-libgcc -static-libstdc++ ^
    -o "%OUT%" 2>&1

::type "%PROJ%temp\build_log.txt"

if errorlevel 1 (
    echo.
    echo BUILD FAILED.
) else (
    echo.
    echo Build succeeded: %OUT%
    echo Copying DLLs...
    copy /y "C:\msys64\ucrt64\bin\glfw3.dll" "%PROJ%bin\" >nul
    copy /y "C:\msys64\ucrt64\bin\libwinpthread-1.dll" "%PROJ%bin\" >nul
)

pause
endlocal
