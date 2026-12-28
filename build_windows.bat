@echo off
rem Requisitos: Visual Studio 2022 (Desarrollo para el escritorio con C++), CMake y Git
cd /d "%~dp0"
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 || goto error
cmake --build build --config Release --parallel || goto error
echo.
echo LISTO. El plugin esta en: build\GodinSabroli_artefacts\Release\VST3\
echo Copie la carpeta "Guitarra Godin Sabroli.vst3" a C:\Program Files\Common Files\VST3\
pause
exit /b 0
:error
echo.
echo LA COMPILACION FALLO. Copie los mensajes de error de arriba.
pause
exit /b 1
