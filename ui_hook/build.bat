@echo off
chcp 65001 >nul
cd /d "%~dp0"

set PATH=C:\msys64\mingw32\bin;%PATH%
gcc.exe -O2 -shared -s -finput-charset=UTF-8 -fexec-charset=UTF-8 -o "..\shfl_ui_ru.dll" shfl_ui_ru.c portable_saves.c -luser32 -lgdi32 -lcomctl32 -lshell32
if %ERRORLEVEL% equ 0 (
    echo [OK] Built ..\shfl_ui_ru.dll
) else (
    echo [ERROR] Build failed
)
pause
