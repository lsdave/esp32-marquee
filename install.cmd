@echo off
cd /d "%~dp0"
if exist .setup\Scripts\python.exe goto deps
py -3 -m venv .setup || goto fail
:deps
.setup\Scripts\python.exe -m pip install esptool==4.8.1 || goto fail
.setup\Scripts\python.exe install.py || goto fail
pause
exit /b 0
:fail
echo Setup failed. Check Python 3, internet access and COM6.
pause
exit /b 1
