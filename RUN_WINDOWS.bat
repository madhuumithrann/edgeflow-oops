@echo off
setlocal
cd /d "%~dp0"
where python >nul 2>nul
if errorlevel 1 goto usepy
python server.py
goto done
:usepy
py -3 server.py
:done
if errorlevel 1 echo Launch failed. Check build.log for the exact compiler diagnostic.
pause
