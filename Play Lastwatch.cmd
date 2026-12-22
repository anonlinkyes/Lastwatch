@echo off
setlocal
rem No PowerShell execution policy changes are needed.
set "Project=%~dp0Lastwatch.uproject"
set "UE=%LASTWATCH_ENGINE%"
if not defined UE (
    for /d %%G in ("%ProgramFiles%\Epic Games\UE_5.*" "C:\Epic Games\UE_5.*" "C:\UE_5.*" "%USERPROFILE%\Epic Games\UE_5.*") do (
        if exist "%%~fG\Engine\Build\BatchFiles\Build.bat" if exist "%%~fG\Engine\Binaries\Win64\UnrealEditor.exe" set "UE=%%~fG"
    )
)
if not exist "%UE%\Engine\Build\BatchFiles\Build.bat" (
    echo No Unreal Engine 5 installation found yet.
    echo For a custom location, set LASTWATCH_ENGINE to your UE_5.x directory.
    if /i not "%~1"=="check" pause
    exit /b 1
)
echo Engine directory "%UE%"
if /i "%~1"=="check" exit /b 0
call "%UE%\Engine\Build\BatchFiles\Build.bat" LastwatchEditor Win64 Development -Project="%Project%" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=3 -NoUBA
if errorlevel 1 (
    echo.
    echo Build failed. See the compiler message above.
    pause
    exit /b 1
)
set "Map=/Engine/Maps/Entry"
if /i "%~1"=="host" set "Map=/Engine/Maps/Entry?listen"
if /i "%~1"=="join" (
    if "%~2"=="" (
        echo Supply the host's LAN address after join.
        exit /b 1
    )
    set "Map=%~2"
)
start "Lastwatch" "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" "%Project%" "%Map%" -game -windowed -ResX=1440 -ResY=810 -NoSplash -NoLiveCoding
endlocal
