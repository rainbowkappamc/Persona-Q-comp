@echo off
call "%~dp0platform\3ds\build.bat" %*
exit /b %ERRORLEVEL%
