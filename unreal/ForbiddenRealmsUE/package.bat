@echo off
call "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%~dp0ForbiddenRealms.uproject" -noP4 -platform=Win64 -clientconfig=Development -cook -build -stage -pak -archive -archivedirectory="%~dp0Packaged" -map=/Engine/Maps/Entry
echo PACKAGE_EXIT=%ERRORLEVEL%
