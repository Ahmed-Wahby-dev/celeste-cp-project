@echo off
set PATH=C:\mingw13\mingw64\bin;%PATH%
setlocal enabledelayedexpansion
if not exist build mkdir build
set FILES=
for %%f in (src\*.cpp) do set FILES=!FILES! %%f
g++ !FILES! -o build/celeste.exe -I External/SFML/include -L External/SFML/lib -lsfml-graphics -lsfml-window -lsfml-audio -lsfml-system
if errorlevel 1 exit /b 1
copy /Y External\SFML\bin\*.dll build >nul
if exist assets copy /Y assets\* build >nul
echo Build OK