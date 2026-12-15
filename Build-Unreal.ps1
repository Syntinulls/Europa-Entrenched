param(
    [string]$Engine = "$env:USERPROFILE\Epic Games\UE_5.9",
    [ValidateSet("All","Editor","Material","Package","Repack")][string]$Step = "All"
)
$ErrorActionPreference = "Stop"
$project = Join-Path $PSScriptRoot 'Unreal\Europa.uproject'
$batch = Join-Path $Engine 'Engine\Build\BatchFiles'
$editor = Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$material = Join-Path $PSScriptRoot 'Unreal\material.py'
$dest = Join-Path $PSScriptRoot 'Builds\Unreal'
if ($Step -in 'All','Editor') {
    & "$batch\Build.bat" EuropaEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE -Unattended -NoUBA
    if ($LASTEXITCODE) {throw "Editor build failed ($LASTEXITCODE)"}
}
if ($Step -in 'All','Material') {
    & $editor $project -run=pythonscript "-script=$material" -unattended -nop4 -nullrhi -nosound -stdout -NoSplash
    if ($LASTEXITCODE -or !(Test-Path "$PSScriptRoot\Unreal\Content\Surface\M_Dive.uasset")) {throw 'Material generation failed'}
}
if ($Step -in 'All','Package','Repack') {
    $flags = @('-build','-cook')
    if ($Step -eq 'Repack') {$flags=@('-build','-skipcook')}
    & "$batch\RunUAT.bat" BuildCookRun "-project=$project" -noP4 -unattended -platform=Win64 -clientconfig=Development @flags -stage -pak -archive "-archivedirectory=$dest" -nodebuginfo -nocompileeditor -utf8output
    if ($LASTEXITCODE) {throw "Packaging failed ($LASTEXITCODE)"}
}
