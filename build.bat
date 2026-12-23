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
    echo Place glad.c here and include\glad.h + include\khrplatform.h
    pause & exit /b 1
)

:: ---- Test compiler ----
echo Testing compiler...
"%GPP%" --version 2>&1
if errorlevel 1 (
    echo ERROR: g++ failed to run - may be missing runtime DLLs
    pause & exit /b 1
)

:: ---- Clean bin ----
echo Cleaning bin...
if exist "%PROJ%bin" rd /s /q "%PROJ%bin"
mkdir "%PROJ%bin"

:: ---- Compile ----
echo Compiling...
"%GPP%" "%PROJ%main.cpp" "%PROJ%glad.c" ^
    "%PROJ%imgui.cpp" "%PROJ%imgui_draw.cpp" "%PROJ%imgui_tables.cpp" "%PROJ%imgui_widgets.cpp" "%PROJ%imgui_demo.cpp" ^
    "%PROJ%imgui_impl_glfw.cpp" "%PROJ%imgui_impl_opengl3.cpp" ^
    -I"%INC%" ^
    -I"%PROJ%include" ^
    -I"%PROJ%include\imgui" ^
    -I"%PROJ%include\imgui\backends" ^
    -I"%PROJ%importLocal" ^
    -DIMGUI_IMPL_OPENGL_LOADER_CUSTOM ^
    -L"%LIB%" ^
    -lglfw3 -lopengl32 -lgdi32 -luser32 -lshell32 -lwinmm -ldwmapi ^
    -static-libgcc -static-libstdc++ ^
    -o "%OUT%" 2>&1

if errorlevel 1 (
    echo.
    echo BUILD FAILED.
) else (
    echo.
    echo Build succeeded: %OUT%
    echo Copying DLLs...
    copy /y "C:\msys64\ucrt64\bin\glfw3.dll" "%PROJ%bin\" >nul
    copy /y "C:\msys64\ucrt64\bin\libwinpthread-1.dll" "%PROJ%bin\" >nul
    @REM copy /y "C:\Coding Projects\assimp\build-mingw\bin\libassimp-6.dll" "%PROJ%bin\" >nul

    echo Copying Assets...
    xcopy /E /I /Y "%PROJ%textures" "%PROJ%bin\textures" >nul
    xcopy /E /I /Y "%PROJ%shaders" "%PROJ%bin\shaders" >nul
    xcopy /E /I /Y "%PROJ%sound" "%PROJ%bin\sound" >nul
    copy /y "%PROJ%opengl.ico" "%PROJ%bin\" >nul

    echo Done! Running...
    bin\app.exe
)

endlocal