@echo off
setlocal
if not defined DUNGEON_UE_ROOT if exist "D:\Dev02\UnrealEngine-5.8\Engine\Binaries\Win64\UnrealEditor.exe" set "DUNGEON_UE_ROOT=D:\Dev02\UnrealEngine-5.8"
if not defined DUNGEON_UE_ROOT set "DUNGEON_UE_ROOT=G:\GitHub\Dev02\UnrealEngine-5.8"
set "EDITOR=%DUNGEON_UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe"
if not exist "%EDITOR%" (
    echo Set DUNGEON_UE_ROOT to the UE 5.8 installation used to build DevKitEditor.
    pause
    exit /b 1
)
echo === Compiling DevKitEditor (Win64 Development) ...
call "%DUNGEON_UE_ROOT%\Engine\Build\BatchFiles\Build.bat" DevKitEditor Win64 Development -project="%~dp0DevKit.uproject" -waitmutex
if errorlevel 1 (
    echo [ERROR] Build failed, the game was not started. Close any open DevKit editor and check the errors above.
    pause
    exit /b 1
)
"%EDITOR%" "%~dp0DevKit.uproject" "/Game/RTS/RTS_Dungeon?game=/Script/DevKit.DungeonGameMode" -game -windowed -ResX=1280 -ResY=720 %*


