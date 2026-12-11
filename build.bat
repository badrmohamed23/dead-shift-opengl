@echo off
rem Builds the game with MinGW g++ on this PC.
rem (In Visual Studio, open Template.sln instead and press F5.)
cd /d "%~dp0"
g++ -std=c++17 -O2 main.cpp src/glad.c -o DarkPassenger.exe ^
    -I deps/install/include -I include ^
    -L deps/install/lib -lassimp -lzlibstatic -lglfw3 -lopengl32 -lgdi32 ^
    -static
if errorlevel 1 (
    echo Build failed.
    exit /b 1
)
echo Built DarkPassenger.exe
