param(
    [string]$Engine = "$env:USERPROFILE\Epic Games\UE_5.9",
    [ValidateSet("All","Editor","Material","Sound","Art","Package","Repack")][string]$Step = "All",
    # Folder under Builds. The First Sound reference build stays in Builds\Unreal.
    # Package Prototype 01 beside it with -Archive Prototype01.
    [string]$Archive = "Unreal",
    # Folder with the Prototype 01 art and its Import.csv. Name a kept copy to build from an earlier delivery.
    [string]$ArtFrom = "Art\P01-Final"
)
$ErrorActionPreference = "Stop"
$project = Join-Path $PSScriptRoot 'Unreal\Europa.uproject'
$batch = Join-Path $Engine 'Engine\Build\BatchFiles'
$editor = Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$material = Join-Path $PSScriptRoot 'Unreal\material.py'
$sound = Join-Path $PSScriptRoot 'Unreal\sound.py'
$art = Join-Path $PSScriptRoot 'Unreal\art.py'
$dest = Join-Path $PSScriptRoot "Builds\$Archive"
if ($Step -in 'All','Editor') {
    & "$batch\Build.bat" EuropaEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE -Unattended -NoUBA
    if ($LASTEXITCODE) {throw "Editor build failed ($LASTEXITCODE)"}
}
if ($Step -in 'All','Material') {
    & $editor $project -run=pythonscript "-script=$material" -unattended -nop4 -nullrhi -nosound -stdout -NoSplash
    if ($LASTEXITCODE -or !(Test-Path "$PSScriptRoot\Unreal\Content\Surface\M_Dive.uasset")) {throw 'Material generation failed'}
}
if ($Step -in 'All','Sound') {
    # Prototype 01 sounds: Art\Audio\P01, what the manifests of Art\P01-Final and Art\P01-Impact list, and the helmet warnings of Art\P01-Step3. Skipped when none of those is newer than the last import.
    $out = Join-Path $PSScriptRoot 'Unreal\Content\P01\Sound'
    $made = Get-ChildItem $out -Filter *.uasset -ErrorAction SilentlyContinue | Sort-Object LastWriteTime | Select-Object -First 1
    $cues = foreach ($part in 'Art\P01-Final','Art\P01-Impact') {
        $list = Join-Path $PSScriptRoot "$part\Import.csv"
        Get-Item $list
        Import-Csv $list | Where-Object Asset -like 'Audio/*.wav' | ForEach-Object {Get-Item (Join-Path $PSScriptRoot "$part\$($_.Asset)")}
    }
    $cues = @($cues) + @('Candidates.csv','Audio\Helmet-Low.wav','Audio\Helmet-Critical.wav','Audio\Helmet-Depleted.wav' | ForEach-Object {Get-Item (Join-Path $PSScriptRoot "Art\P01-Step3\$_")})   # the helmet's spoken warnings
    $newest = @(Get-ChildItem (Join-Path $PSScriptRoot 'Art\Audio\P01') -Filter *.wav) + $cues | Sort-Object LastWriteTime | Select-Object -Last 1
    $due = !$made -or $made.LastWriteTime -lt $newest.LastWriteTime -or $made.LastWriteTime -lt (Get-Item $sound).LastWriteTime
    if ($due -or $Step -eq 'Sound') {
        & $editor $project -run=pythonscript "-script=$sound" -unattended -nop4 -nullrhi -nosound -stdout -NoSplash
        if ($LASTEXITCODE -or !(Test-Path (Join-Path $out 'Helmet_Depleted.uasset'))) {throw 'Sound import failed'}
    }
}
if ($Step -in 'All','Art') {
    # Prototype 01 art, imported from $ArtFrom and checked against its manifest. Skipped when the last import used the same folder and nothing is newer.
    $done = Join-Path $PSScriptRoot 'Unreal\Intermediate\P01\Imported.txt'
    $from = $ArtFrom
    $water = Join-Path $PSScriptRoot 'Art\P01-Impact'   # the hatch impact pictures, by the same kind of list
    if (![IO.Path]::IsPathRooted($from)) {$from = Join-Path $PSScriptRoot $from}
    $from = [IO.Path]::GetFullPath($from).TrimEnd('\')
    $newest = @(Import-Csv (Join-Path $from 'Import.csv') | ForEach-Object {Get-Item (Join-Path $from $_.Asset)}) + (Get-Item $art) + @(Import-Csv (Join-Path $water 'Import.csv') | Where-Object Asset -like 'Water/*' | ForEach-Object {Get-Item (Join-Path $water $_.Asset)}) + (Get-ChildItem (Join-Path $PSScriptRoot 'Art\Instruments\PNG\*.png'), (Join-Path $PSScriptRoot 'Art\Fonts\IBM-Plex-Mono\*')) + @('Candidates.csv','Wrist\Diver.glb','Pod\Plate.png' | ForEach-Object {Get-Item (Join-Path $PSScriptRoot "Art\P01-Step3\$_")}) | Sort-Object LastWriteTime | Select-Object -Last 1
    $there = Test-Path (Join-Path $PSScriptRoot 'Unreal\Content\P01\Art\Pod_Shell.uasset')
    if ($Step -eq 'Art' -or !$there -or !(Test-Path $done) -or (Get-Content $done -Raw).Trim() -ne $from -or (Get-Item $done).LastWriteTime -lt $newest.LastWriteTime) {
        Remove-Item $done -ErrorAction SilentlyContinue
        $env:EUROPA_ART = $from
        & $editor $project -run=pythonscript "-script=$art" -unattended -nop4 -nullrhi -nosound -stdout -NoSplash
        if ($LASTEXITCODE -or !(Test-Path $done)) {throw 'Art import failed'}
    }
}
if ($Step -in 'All','Package','Repack') {
    $flags = @('-build','-cook')
    if ($Step -eq 'Repack') {$flags=@('-build','-skipcook')}
    & "$batch\RunUAT.bat" BuildCookRun "-project=$project" -noP4 -unattended -platform=Win64 -clientconfig=Development @flags -stage -pak -archive "-archivedirectory=$dest" -nodebuginfo -nocompileeditor -utf8output
    if ($LASTEXITCODE) {throw "Packaging failed ($LASTEXITCODE)"}
    # Europa.exe alone still opens First Sound. Prototype 01 is selected by its game mode alias.
    $play = '@echo off', 'start "" /D "%~dp0" "%~dp0Europa.exe" "/Engine/Maps/Entry?game=P01" -windowed -ResX=1280 -ResY=720 -ExecCmds="t.MaxFPS 120" %*'
    Copy-Item (Join-Path $PSScriptRoot 'Art\Fonts\IBM-Plex-Mono\OFL.txt') (Join-Path $dest 'Windows\IBM Plex Mono license.txt')
    Set-Content -Path (Join-Path $dest 'Windows\Play Prototype 01.cmd') -Value $play -Encoding ascii
}
