@echo off
setlocal
set "MSYSTEM=MINGW64"
set "CHERE_INVOKING=1"
cd /d "%~dp0"
if not exist "C:\msys64\usr\bin\bash.exe" (echo ERRORE: MSYS2 non trovato.& exit /b 1)
echo Compilazione locale mGBA 0.10.5 e Smeraldo HD...
"C:\msys64\usr\bin\bash.exe" -lc "bash '/c/Giochi/Sviluppo/Emerald HD/scripts/build-local.sh'" > "_migration\build-local.log" 2>&1
set "BUILD_EXIT=%ERRORLEVEL%"
type "_migration\build-local.log"
echo BUILD_EXIT=%BUILD_EXIT%
exit /b %BUILD_EXIT%
