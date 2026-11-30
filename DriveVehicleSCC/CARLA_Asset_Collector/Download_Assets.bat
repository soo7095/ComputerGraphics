@echo off
setlocal
cd /d "%~dp0"
python --version
if errorlevel 1 goto failed
python -m pip install -r requirements.txt
if errorlevel 1 goto failed
python download_assets.py %*
if errorlevel 1 goto failed
pause
exit /b 0
:failed
echo Failed. Please send the console output.
pause
exit /b 1
