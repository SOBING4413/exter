@echo off
setlocal EnableDelayedExpansion
chcp 65001 >nul
title ExterCore - Build Release
cd /d "%~dp0"

echo ==================================================
echo   ExterCore  -  Clean + Build (RELEASE x64)
echo ==================================================

REM ---------- 1. HAPUS CACHE / HASIL BUILD LAMA ----------
echo [1/4] Membersihkan cache...
if exist ".vs"          rmdir /s /q ".vs"
if exist "Build"        rmdir /s /q "Build"
if exist "ipch"         rmdir /s /q "ipch"
if exist "x64"          rmdir /s /q "x64"
if exist "Loader\x64"   rmdir /s /q "Loader\x64"
if exist "Loader\Build" rmdir /s /q "Loader\Build"
del /s /q *.VC.db *.VC.opendb *.ipch *.obj *.pch *.pdb *.ilk *.idb *.tlog *.user >nul 2>&1

REM ---------- 2. CARI VISUAL STUDIO ----------
echo [2/4] Mencari Visual Studio...
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
  echo GAGAL: Visual Studio tidak ditemukan. Pasang Visual Studio dengan workload "Desktop development with C++".
  pause & exit /b 1
)
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.Component.MSBuild -property installationPath`) do set "VSPATH=%%i"
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.Component.MSBuild -property installationVersion`) do set "VSVER=%%i"
if not defined VSPATH (
  echo GAGAL: MSBuild / C++ tools tidak ada. Pasang workload "Desktop development with C++".
  pause & exit /b 1
)
for /f "delims=." %%a in ("%VSVER%") do set "VSMAJOR=%%a"
set "TOOLSET=v143"
if "%VSMAJOR%"=="16" set "TOOLSET=v142"
if "%VSMAJOR%"=="17" set "TOOLSET=v143"
if "%VSMAJOR%"=="18" set "TOOLSET=v145"
echo     VS: %VSPATH%  (toolset %TOOLSET%)

call "%VSPATH%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 ( echo GAGAL: vcvars64.bat & pause & exit /b 1 )

REM ---------- 2b. SIAPKAN LUA (untuk fitur skrip .lua) ----------
if not exist "vendor\lua\src\lua.h" (
  echo     Mengunduh Lua 5.4.7 untuk fitur skrip ^(sekali saja^)...
  powershell -NoProfile -Command "try { [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12; Invoke-WebRequest -UseBasicParsing 'https://www.lua.org/ftp/lua-5.4.7.tar.gz' -OutFile '%TEMP%\exter_lua.tar.gz' } catch { exit 1 }"
  if exist "%TEMP%\exter_lua.tar.gz" (
    tar -xzf "%TEMP%\exter_lua.tar.gz" -C "%TEMP%"
    if exist "%TEMP%\lua-5.4.7\src\lua.h" xcopy /e /i /y /q "%TEMP%\lua-5.4.7\src" "vendor\lua\src" >nul
    rmdir /s /q "%TEMP%\lua-5.4.7" >nul 2>&1
    del /q "%TEMP%\exter_lua.tar.gz" >nul 2>&1
  )
)
if exist "vendor\lua\src\lua.h" (
  echo     Lua: OK
) else (
  echo     PERINGATAN: Lua tidak terpasang ^(tidak ada internet?^). DLL tetap dibuild tanpa fitur skrip.
  echo     Untuk mengaktifkan: taruh source Lua 5.4 ^(isi folder "src"^) di vendor\lua\src lalu jalankan Build.bat lagi.
)

REM ---------- 3. BUILD DLL ----------
echo [3/4] Build ExterCore.dll (Release x64)...
msbuild "ExterCore.vcxproj" /nologo /m /t:Rebuild /p:Configuration=Release /p:Platform=x64 /p:PlatformToolset=%TOOLSET% /v:minimal
if errorlevel 1 ( echo. & echo GAGAL membuild ExterCore.dll - lihat error di atas. & pause & exit /b 1 )

REM ---------- 4. BUILD LOADER ----------
echo [4/4] Build Loader.exe (Release x64)...
msbuild "Loader\Loader.vcxproj" /nologo /m /t:Rebuild /p:Configuration=Release /p:Platform=x64 /p:PlatformToolset=%TOOLSET% /v:minimal
if errorlevel 1 ( echo. & echo GAGAL membuild Loader.exe - lihat error di atas. & pause & exit /b 1 )

REM ---------- BERSIHKAN FILE SAMPAHAN, SISAKAN HASIL ----------
if exist "Build\Intermediate" rmdir /s /q "Build\Intermediate"
del /q "Build\Release\*.pdb" "Build\Release\*.exp" "Build\Release\*.lib" "Build\Release\*.ilk" >nul 2>&1

if exist "scripts" xcopy /e /i /y /q "scripts" "Build\Release\scripts" >nul
echo.
echo ==================================================
echo   SELESAI! Hasil ada di: %~dp0Build\Release\
echo     - ExterCore.dll
echo     - Loader.exe   (jalankan ini setelah GTA V terbuka)
echo     - scripts\     (taruh skrip .lua di sini, muncul otomatis di menu)
echo ==================================================
explorer "%~dp0Build\Release"
pause
