@echo off
setlocal
cd /d "%~dp0"
set "AURORA_ART=%~dp0app/summit.png"
set "AURORA_3D=1"
set "SDL_RENDER_DRIVER=opengl"
"%~dp0work\aurora\aurora.exe" --run --game "%~dp0runtime\host\game" --mod Aurora >>"logs\play.log" 2>&1
