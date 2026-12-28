@echo off
chcp 65001 >nul
echo [Ruzgar Gulu v0.1.0] Windows derleme baslatiliyor...
gcc -std=c99 -O2 -Wall -Wextra -Iinclude src/main.c src/io_utils.c src/physics.c src/solver.c src/profiles.c src/ui.c -lm -o ruzgar_gulu.exe
if %ERRORLEVEL% EQU 0 (
    echo [BASARILI] ruzgar_gulu.exe olusturuldu!
) else (
    echo [HATA] Derleme basarisiz. GCC (MinGW-w64) yuklu oldugundan emin olun.
)
pause
