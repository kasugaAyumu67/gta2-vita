@echo off
rem Builds the Vita VPK on THIS computer from your own copy of GTA 2.
rem Nothing is uploaded. The game files are used only inside a temporary
rem Docker container, and the leftovers are deleted at the end.
rem Usage: drag your GTA 2 folder onto this file, or run it and type the path.
setlocal
cd /d "%~dp0\.."

set "GAME=%~1"
if "%GAME%"=="" set /p "GAME=Carpeta de GTA 2 (la que contiene gta2.exe): "
if not exist "%GAME%\gta2.exe" (
  echo No encuentro gta2.exe en "%GAME%"
  pause & exit /b 1
)
if not exist "%GAME%\binkw32.dll" (
  echo No encuentro binkw32.dll en "%GAME%"
  pause & exit /b 1
)

where docker >nul 2>&1 || (
  echo Docker no esta instalado. Instala Docker Desktop: https://www.docker.com/products/docker-desktop
  pause & exit /b 1
)
docker info >nul 2>&1 || (
  echo Docker no esta corriendo. Abre Docker Desktop, espera a que diga "running" y vuelve a intentar.
  pause & exit /b 1
)

echo Compilando. La primera vez descarga la imagen de VitaSDK (es grande) y tarda bastante.
docker run --rm -v "%CD%:/src" -v "%GAME%:/game:ro" -w /src vitasdk/vitasdk:latest bash /src/tools/build_vpk_in_container.sh
if errorlevel 1 (
  echo.
  echo La compilacion fallo. Copia el mensaje de error de arriba (no contiene codigo del juego) y pidelo ayuda.
  pause & exit /b 1
)

echo.
echo Listo: %CD%\build_out\gta2_vita.vpk
echo Copialo a la Vita tu mismo (VitaShell). No lo subas al repo.
pause
