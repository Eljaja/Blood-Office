@echo off
setlocal
cd /d "%~dp0.." || exit /b 1

set "TASK=Blood Office Star History"
set "TIME=04:00"
if not "%~1"=="" set "TIME=%~1"

echo [star-history] Registering daily Windows task "%TASK%" at %TIME%...
schtasks /Create /TN "%TASK%" /TR "\"%~dp0update-star-history.bat\"" /SC DAILY /ST %TIME% /F
if errorlevel 1 (
  echo [star-history] ERROR: failed to create the scheduled task.
  echo [star-history] Open Task Scheduler or run this file from an Administrator prompt.
  exit /b 1
)

echo [star-history] Installed. Test it now with:
echo   schtasks /Run /TN "%TASK%"
echo Remove it with:
echo   schtasks /Delete /TN "%TASK%" /F
exit /b 0
