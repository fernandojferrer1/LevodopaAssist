@echo off
set PATH=C:\Program Files\nodejs;%PATH%
rem Ruta larga explicita: vite/libuv falla si el cwd es una ruta corta 8.3
cd /d "C:\Users\Fer Ferrer\OneDrive\Documents\LevodopaAssist\webapp\frontend"
call npm run dev
