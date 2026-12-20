@echo off
cd /d "%~2" 2>nul
if "%~2"=="" cd /d "%CD%"
"C:\Program Files\Git\cmd\git.exe" config --local --unset core.hooksPath 2>nul
exit /b 0