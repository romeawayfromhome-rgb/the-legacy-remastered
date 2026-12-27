@echo off
cd /d "%~dp0Packaged\Windows"
ForbiddenRealms.exe -windowed -ResX=1600 -ResY=900 -FRTest -log
echo TEST_EXIT=%ERRORLEVEL%
