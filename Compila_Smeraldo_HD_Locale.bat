@echo off
setlocal
set "MSYSTEM=MINGW64"
set "CHERE_INVOKING=1"
set "MSYS2_PATH_TYPE=inherit"
if not exist "C:\msys64\usr\bin\bash.exe" (echo ERRORE: MSYS2 non installato.& pause & exit /b 1)
cd /d "%~dp0"
"C:\msys64\usr\bin\bash.exe" -lc "bash '/c/Giochi/Sviluppo/Emerald HD/build-local-mgba.sh'"
set "EXIT=%ERRORLEVEL%"
echo BUILD_EXIT=%EXIT%
if not "%EXIT%"=="0" pause
exit /b %EXIT%
