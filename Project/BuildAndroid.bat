@echo off
setlocal
if not defined UE56_ROOT for /f "tokens=2,*" %%I in ('reg query "HKLM\SOFTWARE\EpicGames\Unreal Engine\5.6" /v InstalledDirectory 2^>nul') do set "UE56_ROOT=%%J"
if not defined STUDIO_TOOLS set "STUDIO_TOOLS=D:\CodeXLocal\Android_UE56"
set "JAVA_HOME=%STUDIO_TOOLS%\Jdk"
set "ANDROID_HOME=%STUDIO_TOOLS%\Sdk"
set "ANDROID_SDK_ROOT=%ANDROID_HOME%"
set "NDKROOT=%ANDROID_HOME%\ndk\27.2.12479018"
set "NDK_ROOT=%NDKROOT%"
set "GRADLE_USER_HOME=%STUDIO_TOOLS%\gradle"
set "PATH=%JAVA_HOME%\bin;%ANDROID_HOME%\platform-tools;%PATH%"
if not exist "%UE56_ROOT%\Engine\Binaries\Android\UnrealGame.target" exit /b 2
if not exist "%NDKROOT%\source.properties" exit /b 3
if not exist "%JAVA_HOME%\bin\java.exe" exit /b 4
if not exist "%~dp0Binaries\Win64\UnrealEditor-CarShowcase.dll" call "%~dp0BuildEditor.bat"
if not exist "%~dp0Binaries\Win64\UnrealEditor-CarShowcase.dll" exit /b 5
call "%UE56_ROOT%\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=%~dp0CarShowcase.uproject" -nop4 -unattended -installed -nocompileeditor -platform=Android -cookflavor=ASTC -clientconfig=Development -build -cook -stage -pak -iostore -package -archive -nodebuginfo "-UbtArgs=-MaxParallelActions=2" "-archivedirectory=%~dp0Saved\AndroidBuild"
exit /b %ERRORLEVEL%