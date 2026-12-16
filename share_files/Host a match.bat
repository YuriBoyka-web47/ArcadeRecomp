@echo off
setlocal EnableExtensions DisableDelayedExpansion
title Neo Geo online - host a match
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
echo  This PC's addresses. Your friend needs ONE of them:
for /f "tokens=2 delims=:" %%a in ('ipconfig ^| findstr /c:"IPv4"') do echo     %%a
echo.
echo  - Same Wi-Fi or cable network: usually the one that starts with 192.168 or 10.
echo  - Over the internet: read GUIDE.txt, part 5.
echo.
echo  If Windows asks about the firewall, choose "Allow".
echo  The first time with a game it takes about a minute before the game window opens.
echo  The game stands still until your friend has joined. You are player 1.
echo.
"%~dp0arcade-launcher.exe" "%GAME%" --scale 3 --host 7845 2>online_log.txt
if errorlevel 1 goto failed
goto end

:nogame
echo.
echo Could not find that game file.
pause
goto end

:failed
echo.
echo The game did not start, or it ended with a problem. The last lines of online_log.txt:
powershell -NoProfile -Command "Get-Content online_log.txt -Tail 8"
pause

:end
endlocal
