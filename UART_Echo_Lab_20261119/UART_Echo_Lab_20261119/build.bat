@echo off
setlocal
set UV4=D:\Keil\KEIL_MDK\UV4\UV4.exe
set PROJ=%~dp0MDK-ARM\UART_Echo_Lab.uvprojx
set LOG=%~dp0build.log
"%UV4%" -b "%PROJ%" -j0 -o "%LOG%"
set RC=%ERRORLEVEL%
type "%LOG%"
echo.
echo UV4 exit code: %RC%   (0=ok, 1=warnings, 2=errors)
endlocal
