@echo off
setlocal
title UTools - Build
set "DKP=C:\devkitPro"
if not exist "%DKP%\msys2\usr\bin\bash.exe" (
  echo devkitPro not found in %DKP% / No se encontro devkitPro en %DKP%
  pause & exit /b 1
)
cd /d "%~dp0"
set CHERE_INVOKING=1
set MSYSTEM=MSYS
echo ==== Installing dependencies / Instalando dependencias ====
"%DKP%\msys2\usr\bin\bash.exe" -lc "export DEVKITPRO=/opt/devkitpro DEVKITPPC=/opt/devkitpro/devkitPPC; bash scripts/setup.sh"
if errorlevel 1 ( echo Dependency install failed. & pause & exit /b 1 )
echo ==== Building / Compilando ====
"%DKP%\msys2\usr\bin\bash.exe" -lc "export DEVKITPRO=/opt/devkitpro DEVKITPPC=/opt/devkitpro/devkitPPC PATH=/opt/devkitpro/tools/bin:/opt/devkitpro/devkitPPC/bin:$PATH; make clean; make 2>&1 | tee build.log; exit ${PIPESTATUS[0]}"
if errorlevel 1 ( echo. & echo BUILD ERROR - see build.log & pause & exit /b 1 )
if not exist "dist\wiiu\apps\UTools" mkdir "dist\wiiu\apps\UTools"
copy /y "UTools.wuhb" "dist\wiiu\apps\UTools\UTools.wuhb" >nul
copy /y "UTools.rpx" "dist\wiiu\apps\UTools\UTools.rpx" >nul
echo.
echo DONE. Copy the "dist\wiiu" folder to the root of your SD card.
echo LISTO. Copia la carpeta "dist\wiiu" a la raiz de tu SD.
pause
