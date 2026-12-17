@echo off
setlocal
rem Legacy compatibility: EmeraldHD.exe builds directly, without this BAT.
call "%~dp0Compila_Smeraldo_HD_Locale.bat" %*
exit /b %ERRORLEVEL%
