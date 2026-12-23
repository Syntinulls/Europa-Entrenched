param(
    [string]$Engine = "$env:USERPROFILE\Epic Games\UE_5.9",
    [ValidateSet("All","Editor","Sound","Art","Package","Repack")][string]$Step = "All",
    # Folder under Builds. Each step has its own, so an approved build stays as it was.
    [string]$Archive = "Prototype02-Step07"
)
# Builds Prototype 02 from this folder alone. Every path below starts at $PSScriptRoot, so the folder can be moved or copied.
$ErrorActionPreference = "Stop"
$project = Join-Path $PSScriptRoot 'Unreal\EuropaP02.uproject'
$batch = Join-Path $Engine 'Engine\Build\BatchFiles'
$editor = Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
# Forward slashes: Unreal reads a backslash and digits in a script's path as a character code, so a folder named 2026 would break the import.
$sound = (Join-Path $PSScriptRoot 'Unreal\sound.py').Replace('\','/')
$art = (Join-Path $PSScriptRoot 'Unreal\art.py').Replace('\','/')
$kept = Join-Path $PSScriptRoot 'Art\Carryover'     # approved art from Prototype 01, see its README
$cabin = Join-Path $PSScriptRoot 'Art\Cabin'        # Step 02
$third = Join-Path $cabin 'Revision3'              # what the director's feedback changed: the pod, seven screens and the clock's warning
$gear = Join-Path $PSScriptRoot 'Art\Equipment'    # Step 03: the stores, the scanner, the tool clips, the inventory's pictures and five cues
$trip = Join-Path $PSScriptRoot 'Art\Expedition'   # Step 04: ores, loose ice, the seams of the route, the plates of the screens and three cues
$bench = Join-Path $PSScriptRoot 'Art\Fabrication' # Step 05: the service tray, its lever, the two parts, the socket and four cues
$dest = Join-Path $PSScriptRoot "Builds\$Archive"
if (!(Test-Path $editor)) {throw "Unreal Engine 5.9 is not at $Engine. Name its folder with -Engine"}

# The editor writes a security token into this file. It is put back as it was, also after an error, so the token never reaches Git.
$ini = Join-Path $PSScriptRoot 'Unreal\Config\DefaultEngine.ini'
$before = [IO.File]::ReadAllBytes($ini)
trap {[IO.File]::WriteAllBytes($ini, $before); break}

# The files a manifest lists, by full path. Those it still lists but nothing imports any more are named in $except and not looked for.
# The list of Step 04 heads its first column File, the earlier ones Asset.
function Get-Listed($part, $like, $from = $kept, $name = 'Import.csv', $except = '', $column = 'Asset') {
    $list = Join-Path $from "$part\$name"
    Get-Item $list
    Import-Csv $list | Where-Object {$_.$column -like $like -and $_.$column -notlike $except} | ForEach-Object {Get-Item (Join-Path $from "$part\$($_.$column)")}
}
function Get-Newest($files) {($files | Sort-Object LastWriteTime | Select-Object -Last 1).LastWriteTime}

if ($Step -in 'All','Editor') {
    & "$batch\Build.bat" EuropaP02Editor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE -Unattended -NoUBA
    if ($LASTEXITCODE) {throw "Editor build failed ($LASTEXITCODE)"}
}
if ($Step -in 'All','Sound') {
    # Skipped when no source is newer than the last import.
    $out = Join-Path $PSScriptRoot 'Unreal\Content\P02\Sound'
    $made = Get-ChildItem $out -Filter *.uasset -ErrorAction SilentlyContinue | Sort-Object LastWriteTime | Select-Object -First 1
    $cues = @(Get-Listed 'P01-Final' 'Audio/*.wav') + @(Get-Listed 'P01-Impact' 'Audio/*.wav') + @(Get-ChildItem (Join-Path $kept 'Audio\P01') -Filter *.wav) + (Get-Item $sound) +
        @('Candidates.csv','Audio\Helmet-Low.wav','Audio\Helmet-Critical.wav','Audio\Helmet-Depleted.wav' | ForEach-Object {Get-Item (Join-Path $kept "P01-Step3\$_")}) +
        @(Get-Listed 'Audio' '*' $cabin 'Cues.csv' 'Cues/Relay-*') + (Get-Item (Join-Path $cabin 'Import.csv')) +   # the two relays are retired
        @('Import.csv','Audio\Shutdown-Warning.wav' | ForEach-Object {Get-Item (Join-Path $third $_)}) +
        @(Get-Listed '.' 'Audio/*.wav' $gear) +
        @(Get-Listed '.' 'Audio/*.wav' $trip -column File) +
        @(Get-Listed '.' '*.wav' $bench -column File) +
        @(Get-Listed '.' '*.wav' (Join-Path $PSScriptRoot 'Art\Interaction') -column File) +   # Step 05: the refusal cue and seventeen louder masters
        @('Refill_Start','Refill_Loop','Refill_End' | ForEach-Object {Get-Item (Join-Path $PSScriptRoot "Art\Filtration\Refill\$_.wav")}) +
        @('Exert','Recover' | ForEach-Object {Get-Item (Join-Path $PSScriptRoot "Art\Vitals\$_.wav")}) +   # Step 07
        @('Eat','Drink' | ForEach-Object {Get-Item (Join-Path $PSScriptRoot "Art\Vitals\Provisions\$_.wav")}) +
        @(Get-Listed '.' '*.wav' (Join-Path $PSScriptRoot 'Art\Audit') -column File) +   # the director's fifteen picks of the sound audit
        @('B-Cycle','A-Select','A-Press','A-Engage','A-Lock','A-Ready','A-Denied','A-Blocked' | ForEach-Object {Get-Item (Join-Path $PSScriptRoot "Reports\Step-05\$_.wav")})   # the director's picks from sound study 08c
    if ($Step -eq 'Sound' -or !$made -or !(Test-Path (Join-Path $out 'Refill_Loop.uasset')) -or !(Test-Path (Join-Path $out 'Recover.uasset')) -or !(Test-Path (Join-Path $out 'Eat.uasset')) -or !(Test-Path (Join-Path $out 'Drink.uasset')) -or !(Test-Path (Join-Path $out 'Part_Pickup.uasset')) -or $made.LastWriteTime -lt (Get-Newest $cues)) {
        & $editor $project -run=pythonscript "-script=$sound" -unattended -nop4 -nullrhi -nosound -stdout -NoSplash
        if ($LASTEXITCODE -or !(Test-Path (Join-Path $out 'Shutdown_Warning.uasset')) -or !(Test-Path (Join-Path $out 'Item_Blocked.uasset')) -or !(Test-Path (Join-Path $out 'Scan_Loop.uasset')) -or !(Test-Path (Join-Path $out 'Fab_Cycle.uasset')) -or !(Test-Path (Join-Path $out 'Item_Denied.uasset')) -or !(Test-Path (Join-Path $out 'Eat.uasset')) -or !(Test-Path (Join-Path $out 'Drink.uasset')) -or !(Test-Path (Join-Path $out 'Part_Pickup.uasset')) -or (Test-Path (Join-Path $out 'Relay_*.uasset'))) {throw 'Sound import failed'}
    }
}
if ($Step -in 'All','Art') {
    # Skipped when no source is newer than the last import.
    $done = Join-Path $PSScriptRoot 'Unreal\Intermediate\P02\Imported.txt'
    $there = (Test-Path (Join-Path $PSScriptRoot 'Unreal\Content\P02\Art\Pod_Shell.uasset')) -and (Test-Path (Join-Path $PSScriptRoot 'Unreal\Content\P02\Art\Vital_Food_Normal.uasset'))
    $files = @(Get-Listed 'P01-Final' '*') + @(Get-Listed 'P01-Impact' 'Water/*') + (Get-Item $art) + @(Get-ChildItem (Join-Path $kept 'Instruments\PNG\*.png'), (Join-Path $kept 'Fonts\IBM-Plex-Mono\*')) +
        @('Candidates.csv','Wrist\Diver.glb','Pod\Plate.png' | ForEach-Object {Get-Item (Join-Path $kept "P01-Step3\$_")}) +
        @('Import.csv','Models\Bays-R2.glb' | ForEach-Object {Get-Item (Join-Path $cabin $_)}) +
        @(Get-Listed '.' '*' $third) +     # all of the newest list, as art.py checks all of it
        @('Import.csv','Faces\Hatch.png','Layers\Fabricator.png','Type\PanelMeter.png','Layers\Tube.png','Layers\TrendUp.png','Layers\TrendDown.png' | ForEach-Object {Get-Item (Join-Path $cabin "TerminalStudies\Delivery\$_")}) +
        @(Get-Listed '.' '*' $gear) +      # the whole list here too, with the two lists beside it and any picture added to the keys
        @('Handling\Import.csv','Inventory\Textures.csv' | ForEach-Object {Get-Item (Join-Path $gear $_)}) + @(Get-ChildItem (Join-Path $gear 'Inventory\Keys\*.png')) +
        @(Get-Listed '.' '*' $trip -column File) +    # and all of this list, as art.py checks all of it
        (Get-Item (Join-Path $trip 'Gather\Gather.glb')) +   # the raised pickup clip, delivered after the list
        @(Get-Listed '.' '*.png' $bench -column File) +
        @(Get-Listed '.' '*.glb' (Join-Path $PSScriptRoot 'Art\Deposits') 'Dimensions.csv' -column File) +   # Step 05, Deposits 10: three beds and twelve samples
        @(Get-Listed '.' '*' (Join-Path $PSScriptRoot 'Art\Vitals') 'Review02.csv' '*.wav' -column File)   # Step 07: the dials' symbols, three pictures and the two clips
    if ($Step -eq 'Art' -or !$there -or !(Test-Path $done) -or (Get-Item $done).LastWriteTime -lt (Get-Newest $files)) {
        Remove-Item $done -ErrorAction SilentlyContinue
        & $editor $project -run=pythonscript "-script=$art" -unattended -nop4 -nullrhi -nosound -stdout -NoSplash
        if ($LASTEXITCODE -or !(Test-Path $done)) {throw 'Art import failed'}
    }
}
if ($Step -in 'All','Package','Repack') {
    $flags = @('-build','-cook')
    if ($Step -eq 'Repack') {$flags=@('-build','-skipcook')}
    & "$batch\RunUAT.bat" BuildCookRun "-project=$project" -noP4 -unattended -platform=Win64 -clientconfig=Development @flags -stage -pak -archive "-archivedirectory=$dest" -nodebuginfo -nocompileeditor -utf8output
    if ($LASTEXITCODE) {throw "Packaging failed ($LASTEXITCODE)"}
    # EuropaP02.exe alone opens Prototype 02 as well. The launcher adds the window size.
    $play = '@echo off', 'start "" /D "%~dp0" "%~dp0EuropaP02.exe" "/Engine/Maps/Entry?game=P02" -windowed -ResX=1280 -ResY=720 -ExecCmds="t.MaxFPS 120" %*'
    Copy-Item (Join-Path $kept 'Fonts\IBM-Plex-Mono\OFL.txt') (Join-Path $dest 'Windows\IBM Plex Mono license.txt')
    # CC BY 4.0 asks for the credits wherever the sounds go. One file beside the game holds those of every set.
    $credits = 'Art\Vitals\Provisions\Audio-Credits.txt','Art\Audit\Audio-Credits.txt' | ForEach-Object {[IO.File]::ReadAllText((Join-Path $PSScriptRoot $_)).TrimEnd()}
    [IO.File]::WriteAllText((Join-Path $dest 'Windows\Audio-Credits.txt'), ($credits -join "`n`n`n") + "`n")
    Set-Content -Path (Join-Path $dest 'Windows\Play Prototype 02.cmd') -Value $play -Encoding ascii
}
[IO.File]::WriteAllBytes($ini, $before)
