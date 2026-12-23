@echo off
REM Alternatif manual (disarankan memakai Build.bat di folder utama)
REM Jalankan dari "x64 Native Tools Command Prompt for VS"
rc /nologo Loader.rc
cl /nologo /utf-8 /EHsc /O2 /MT /DUNICODE /D_UNICODE Loader.cpp Loader.res /Fe:Loader.exe /link /MANIFEST:EMBED /MANIFESTUAC:"level='requireAdministrator' uiAccess='false'"
if exist Loader.obj del Loader.obj
if exist Loader.res del Loader.res
echo Selesai. Salin Loader.exe ke folder yang sama dengan ExterCore.dll
pause
