@echo off
setlocal
if not defined UE56_ROOT for /f "tokens=2,*" %%I in ('reg query "HKLM\SOFTWARE\EpicGames\Unreal Engine\5.6" /v InstalledDirectory 2^>nul') do set "UE56_ROOT=%%J"
if not exist "%UE56_ROOT%\Engine\Build\BatchFiles\Build.bat" (
 echo Set UE56_ROOT to your local Unreal Engine 5.6 installation.
 exit /b 2
)
call "%UE56_ROOT%\Engine\Build\BatchFiles\Build.bat" CarShowcaseEditor Win64 Development "-Project=%~dp0CarShowcase.uproject" -WaitMutex -MaxParallelActions=2
exit /b %ERRORLEVEL%
