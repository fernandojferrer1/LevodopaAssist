@echo off
set PATH=C:\Program Files\nodejs;%PATH%

start "LevodopaAssist - Backend" /min cmd /c "cd /d ""C:\Users\Fer Ferrer\OneDrive\Documents\LevodopaAssist\webapp\backend"" && npm run dev"
start "LevodopaAssist - Frontend" /min cmd /c "cd /d ""C:\Users\Fer Ferrer\OneDrive\Documents\LevodopaAssist\webapp\frontend"" && npm run dev"

echo Esperando a que la aplicacion arranque...
timeout /t 8 /nobreak >nul

start "" "http://localhost:5173"
