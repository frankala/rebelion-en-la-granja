@echo off
setlocal
set "Juego=%~dp0x64\Release"
if exist "%Juego%\RebelionGranja.exe" if exist "%Juego%\assets\sigilo\duelo\libertad.gif" goto jugar
echo No se encontro la version integrada.
echo Abre RebelionGranja.sln y compila Release ^| x64.
pause
exit /b 1
:jugar
start "" /D "%Juego%" "%Juego%\RebelionGranja.exe"
exit /b %errorlevel%
