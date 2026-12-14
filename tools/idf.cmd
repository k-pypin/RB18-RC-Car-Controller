@echo off
setlocal
pushd "%~dp0.."
set "IDF_TOOLS_PATH=%CD%\.sdk\tools"
call ".sdk\idf\export.bat" >nul
if errorlevel 1 exit /b 1
python "%IDF_PATH%\tools\idf.py" %*
set "result=%errorlevel%"
popd
exit /b %result%
