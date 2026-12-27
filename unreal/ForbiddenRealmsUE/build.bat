@echo off
call "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" ForbiddenRealms Win64 Development -Project="%~dp0ForbiddenRealms.uproject" -WaitMutex -NoHotReload
echo BUILD_EXIT=%ERRORLEVEL%
