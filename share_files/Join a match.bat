@echo off
setlocal EnableExtensions DisableDelayedExpansion
title Neo Geo online - join a match
cd /d "%~dp0"

rem You can also drag a game file onto this .bat file.
set "GAME=%~1"
if not "%GAME%"=="" goto have
if exist last_game.txt set /p GAME=<last_game.txt
set "NEW="
if "%GAME%"=="" echo Drag your game file (for example kof97.zip) into this window, then press Enter.
if not "%GAME%"=="" echo Last time: %GAME%
if not "%GAME%"=="" echo Press Enter to play it again, or drag another game file into this window and press Enter.
set /p "NEW=Game file: "
if defined NEW set "GAME=%NEW%"
:have
if not defined GAME goto nogame
set "GAME=%GAME:"=%"
if not exist "%GAME%" goto nogame
>last_game.txt echo %GAME%

echo.
set "ADDR="
if exist last_address.txt set /p ADDR=<last_address.txt
set "NEW="
if "%ADDR%"=="" echo Type the address your friend (the host) gave you, for example 192.168.1.20, then press Enter.
if not "%ADDR%"=="" echo Last time: %ADDR%
if not "%ADDR%"=="" echo Press Enter to join it again, or type another address and press Enter.
set /p "NEW=Host's address: "
if defined NEW set "ADDR=%NEW%"
if not defined ADDR goto noaddr
set "ADDR=%ADDR: =%"
>last_address.txt echo %ADDR%

echo.
echo  The host must have started "Host a match" first, with the SAME game.
echo  The first time with a game it takes about a minute before the game window opens.
echo  You are player 2, and you play with the player 1 keys of your own PC.
echo.
"%~dp0arcade-launcher.exe" "%GAME%" --scale 3 --join %ADDR% 2>online_log.txt
if errorlevel 1 goto failed
goto end

:nogame
echo.
echo Could not find that game file.
pause
goto end

:noaddr
echo.
echo No address was given.
pause
goto end

:failed
echo.
echo The game did not start, or it ended with a problem. The last lines of online_log.txt:
powershell -NoProfile -Command "Get-Content online_log.txt -Tail 8"
pause

:end
endlocal
