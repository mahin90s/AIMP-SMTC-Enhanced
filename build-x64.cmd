@echo off
setlocal
set "ROOT=%~dp0"
where msbuild >nul 2>nul
if errorlevel 1 (
  echo MSBuild was not found.
  echo You can build without installing Visual Studio on your PC by pushing this project to GitHub
  echo and running the included GitHub Actions workflow: .github/workflows/build-windows.yml
  exit /b 1
)
msbuild "%ROOT%aimp_smtc_sync.sln" /m /p:Configuration=Release /p:Platform=x64 /verbosity:minimal
if errorlevel 1 exit /b %errorlevel%
echo.
echo Build completed:
echo %ROOT%bin\x64\Release\AimpSmtcSync.dll
