@echo off
setlocal
for %%I in ("%~dp0.") do set "root=%%~fI"
rem Windows locks a running Python interpreter. Run from a private copy so
rem the installer can replace its bundled runtime and game files in place.
set "runner=%LOCALAPPDATA%\.AuroraPreview-updates\python"
cd /d "%LOCALAPPDATA%"
"%SystemRoot%\System32\xcopy.exe" "%root%\py\*" "%runner%" /I /D /E /Y /Q >nul
if errorlevel 2 exit /b 1
(
    "%runner%\python.exe" -X utf8 "%root%\app\packaging\updater.py" --installed "%root%" %*
    exit /b
)
