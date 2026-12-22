@echo off
rem Copies the VST3 to the standard folder (run as administrator).
set DEST=%CommonProgramFiles%\VST3
xcopy /E /I /Y "%~dp0VST3\DualSense Synth.vst3" "%DEST%\DualSense Synth.vst3"
echo Installed in %DEST%. Rescan plugins in your DAW (FL Studio: Options > Manage plugins > Find plugins).
pause
