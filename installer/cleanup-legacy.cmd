@echo off
rem Run by the installer after extraction.
rem Removes only this plugin's own files from the locations used before OBS Studio 33.
setlocal
set "OBS_DIR=%ProgramFiles%\obs-studio"
for /f "tokens=2,*" %%A in ('reg query "HKLM\SOFTWARE\OBS Studio" /ve /reg:64 2^>nul ^| find "REG_SZ"') do set "OBS_DIR=%%B"
for /f "tokens=2,*" %%A in ('reg query "HKLM\SOFTWARE\OBS Studio" /ve /reg:32 2^>nul ^| find "REG_SZ"') do set "OBS_DIR=%%B"

call :clean "%OBS_DIR%\obs-plugins\64bit" "%OBS_DIR%\data\obs-plugins\source-dock"
call :clean "%ProgramData%\obs-studio\plugins\source-dock\bin\64bit" ""
rd "%ProgramData%\obs-studio\plugins\source-dock\bin" 2>nul
exit /b 0

:clean
del /q "%~1\source-dock.dll" "%~1\source-dock.pdb" 2>nul
if "%~2"=="" (
  rd "%~1" 2>nul
  exit /b 0
)
for %%L in (de-DE en-US es-ES ja-JP sk-SK zh-CN) do del /q "%~2\locale\%%L.ini" 2>nul
rd "%~2\locale" 2>nul
rd "%~2" 2>nul
exit /b 0
