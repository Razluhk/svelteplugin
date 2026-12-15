@echo off
rem Starts install.ps1 on machines where PowerShell does not run script files
rem by default. The policy is bypassed for this one call only.
rem Parameters are passed on, for example: install.cmd -Theme Light
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1" %*
set "result=%errorlevel%"
echo.
pause
exit /b %result%
