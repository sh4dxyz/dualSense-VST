$ErrorActionPreference = "Stop"
$art = Get-ChildItem -Path build -Directory -Filter "DualSenseSynth_artefacts" | Select-Object -First 1
$rel = Join-Path $art.FullName "Release"
$stage = "stage"
New-Item -ItemType Directory -Force "$stage/VST3" | Out-Null
Copy-Item -Recurse -Force (Join-Path $rel "VST3/DualSense Synth.vst3") "$stage/VST3/"
Copy-Item -Force (Join-Path $rel "Standalone/DualSense Synth.exe") "$stage/"
Copy-Item -Force packaging/windows/install.bat "$stage/"
Compress-Archive -Path "$stage/*" -DestinationPath DualSenseSynth-Windows.zip -Force
