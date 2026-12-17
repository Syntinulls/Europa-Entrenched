# Offline helmet voice study. Microsoft Zira is a local prototype voice.
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$ff='C:/Program Files/Shotcut/ffmpeg.exe'
Add-Type -AssemblyName System.Speech
$voice=New-Object System.Speech.Synthesis.SpeechSynthesizer
$voice.SelectVoice('Microsoft Zira Desktop')
$voice.Rate=0
try {
 foreach($state in 'Low','Critical','Depleted'){
  $voice.SetOutputToWaveFile("$PSScriptRoot/Source-$state.wav")
  $voice.Speak("Oxygen $($state.ToLower()).")
  $voice.SetOutputToNull()
  $chain="aresample=48000,silenceremove=start_periods=1:start_duration=0.01:start_threshold=-55dB:start_silence=0.024,areverse,silenceremove=start_periods=1:start_duration=0.01:start_threshold=-58dB:start_silence=0.11,areverse,highpass=f=310,lowpass=f=5250,acompressor=threshold=0.09:ratio=3:attack=5:release=60,equalizer=f=2100:t=q:w=1.2:g=2.2,asplit=2[a][b];[b]asetrate=47040,aresample=48000,atempo=1.0204,adelay=13,volume=0.25[c];[a][c]amix=normalize=0,tremolo=f=72:d=0.21,asoftclip=type=tanh:threshold=0.56"
  $gain=& $ff -hide_banner -nostdin -i "Source-$state.wav" -filter_complex "$chain,volumedetect" -f null - 2>&1 | Select-String "max_volume: ([-.0-9]+)"
  $db=-9.5-[double]$gain.Matches[0].Groups[1].Value
  & $ff -loglevel error -nostdin -y -i "Source-$state.wav" -filter_complex "$chain,volume=${db}dB" -ar 48000 -c:a pcm_s24le "Voice-$state.wav"
  if($LASTEXITCODE){throw "Voice processing failed"}
  if($state -ne 'Depleted'){
   & $ff -loglevel error -nostdin -y -i "../../P01-Oxygen/$state.wav" -i "Voice-$state.wav" -filter_complex "[0:a][1:a]concat=n=2:v=0:a=1" -c:a pcm_s24le "Helmet-$state.wav"
  } else {Copy-Item "Voice-$state.wav" "Helmet-$state.wav" -Force}
 }
} finally {$voice.Dispose()}
