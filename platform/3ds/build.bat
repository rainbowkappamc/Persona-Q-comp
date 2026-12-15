@echo off
setlocal
pushd "%~dp0" || exit /b 1
set "RESULT=1"
where py.exe >nul 2>&1
if not errorlevel 1 (
    py -3 "%~dp0build.py" %*
    goto result
)
where python.exe >nul 2>&1
if not errorlevel 1 (
    python "%~dp0build.py" %*
    goto result
)
echo Python 3 was not found. Install Python 3 or add it to PATH.
goto finish
:result
set "RESULT=%ERRORLEVEL%"
:finish
if "%RESULT%"=="0" (
    echo.
    echo Build completed: exports\3ds\pq_boot.cia, .cxi, .elf, .3dsx, .assets
) else (
    echo.
    echo Build failed. Existing output, if any, was not rebuilt.
)
popd
pause
exit /b %RESULT%
