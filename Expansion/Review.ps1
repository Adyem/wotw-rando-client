param([int]$Slot=1,[string]$Videos="$env:USERPROFILE\Videos\Ori and the Will of the Wisps",[switch]$DryRun,[switch]$Retry,[switch]$TalentCheck)
$ErrorActionPreference='Stop'
$root=Join-Path $PSScriptRoot 'build\phase1\runtime'
$id='review-'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff')
$run=Join-Path $root $id
$source=Join-Path $root "Practice\SandboxSaves\saveFile$Slot.uberstate"
if($Slot -lt 0 -or $Slot -gt 9 -or !(Test-Path -LiteralPath $source -PathType Leaf)){throw 'Choose an existing practice slot.'}
if(!$TalentCheck){
if(!(Test-Path -LiteralPath $Videos -PathType Container)){throw 'Set -Videos to the existing ShadowPlay game folder.'}

if(!(Get-Process 'NVIDIA Overlay' -ErrorAction SilentlyContinue)){throw 'Enable the NVIDIA overlay first.'}
$settings=Get-Content -Raw -LiteralPath "$env:LOCALAPPDATA\NVIDIA Corporation\NVIDIA Overlay\ShareSettings.json"
if($settings -notmatch '"RecordToggle"\s*:\s*\[\s*18,\s*120\s*\]'){throw 'Expected ShadowPlay manual recording shortcut Alt+F9.'}
if(!(Get-Command ffprobe -ErrorAction SilentlyContinue)){throw 'Install ffprobe or add it to PATH before recording.'}
}
if(Get-Process oriwotw -ErrorAction SilentlyContinue){throw 'Close the previous game first.'}
Add-Type -Path "$PSScriptRoot\ReviewWindow.cs"
function Find-ReviewVideos { Get-ChildItem -LiteralPath $Videos -File -Filter '*.mp4' | Sort-Object LastWriteTime -Descending }
$profile=Join-Path $PSScriptRoot 'Ember.json'
if($DryRun){Write-Output "Ready. Source $source";return}
$null=New-Item -ItemType Directory -Path $run
$null=New-Item -ItemType Directory -Path "$run\SandboxSaves"
Copy-Item -LiteralPath $source -Destination "$run\SandboxSaves\saveFile0.uberstate"
$hash=(Get-FileHash -LiteralPath $source).Hash
$hash | Set-Content "$run\source.sha256"
Set-Content "$run\review.flag" $id
if($TalentCheck){Set-Content "$run\talent.flag" 'recast and menu'}
if($Retry){Set-Content "$run\retry.flag" 'air5 and enemies'}
Write-Output "Run $run"
$old=$env:GENESIS_REVIEW
try {
    $env:GENESIS_REVIEW='1'
    $game=& "$PSScriptRoot\Play.ps1" -PracticeBuild $profile -ReviewId $id
} finally {$env:GENESIS_REVIEW=$old}
$proc=Get-Process -Id $game.Id
$resumed=$false
$timer=[Diagnostics.Stopwatch]::StartNew()
while(!(Test-Path "$run\ready.flag")){
    if($proc.HasExited -or (Test-Path "$run\done.txt") -or $timer.Elapsed.TotalSeconds -gt 145){
        Set-Content "$run\stop.flag" 'startup'
        throw "The copied slot was not ready. No recording started. See $run"
    }
    if(!$resumed -and (Test-Path "$run\continue.flag")){
        Start-Sleep -Milliseconds 2600
        if(!$proc.HasExited -and !(Test-Path "$run\ready.flag")){
            [ReviewWindow]::ContinueGame($proc.Id)
            $resumed=$true
        }
    }
    Start-Sleep -Milliseconds 250
}
if($TalentCheck){
    Set-Content "$run\record.flag" 'check'
    while(!(Test-Path "$run\done.txt")){
        if($proc.HasExited -or $timer.Elapsed.TotalSeconds -gt 180){Set-Content "$run\stop.flag" 'stopped';throw "Test stopped. See $run"}
        Start-Sleep -Milliseconds 250
    }
    Start-Sleep -Seconds 2
    if((Get-FileHash -LiteralPath $source).Hash -ne $hash){throw 'Practice source changed'}
    Get-Content "$run\timeline.csv"
    if(@(Import-Csv "$run\timeline.csv" | Where-Object event -eq 'heal-complete').Count -ne 2){throw 'Recast failed'}
    if(!(Get-ChildItem "$run\Genesis-*.png")){throw 'No menu screenshot'}
    return
}
$existing=@(Find-ReviewVideos)
$before=@($existing | ForEach-Object FullName)
if($existing.Count -gt 0){
    $recent=$existing[0]
    $size=$recent.Length
    Start-Sleep -Milliseconds 750
    $recent.Refresh()
    if($recent.Exists -and $recent.Length -ne $size){
        Set-Content "$run\stop.flag" 'existing recording'
        throw 'A recording appears to be in progress. ShadowPlay was left alone.'
    }
}
if([ReviewWindow]::Foreground() -ne $proc.Id){Set-Content "$run\stop.flag" 'focus';throw 'The game is not in front. Recording cancelled.'}
$toggle=$false
try {
    $started=Get-Date
    [ReviewWindow]::Toggle()
    $toggle=$true
    Write-Output 'ShadowPlay start requested. Keep the game in front. Escape stops the test.'
    Start-Sleep -Seconds 2
    Set-Content "$run\record.flag" 'go'
    while(!(Test-Path "$run\done.txt")){
        if($proc.HasExited -or [ReviewWindow]::Foreground() -ne $proc.Id -or ((Get-Date)-$started).TotalSeconds -gt 240){
            Set-Content "$run\stop.flag" 'stopped'
            break
        }
        Start-Sleep -Milliseconds 200
    }
} finally {
    if($toggle){[ReviewWindow]::Toggle()}
}
Write-Output 'ShadowPlay stop requested.'
for($i=0;$i -lt 45;$i++){
    Start-Sleep -Seconds 1
    $file=Find-ReviewVideos | Where-Object { $_.FullName -notin $before -and $_.Length -gt 10240 } | Select-Object -First 1
    if(!$file){continue}
    $seconds=& ffprobe -v quiet -show_entries format=duration -of default=nw=1:nk=1 $file.FullName
    if($LASTEXITCODE -eq 0 -and $seconds){break}
    $seconds=$null
}
if(!$file -or !$seconds){throw "No finalized ShadowPlay file detected. Check the overlay. Logs saved in $run"}
Copy-Item -LiteralPath $file.FullName -Destination "$run\review.mp4"
if((Get-FileHash -LiteralPath $source).Hash -ne $hash){throw 'Practice source changed during this run.'}
Write-Output "Video $run\review.mp4  ($seconds seconds)"
if(Test-Path "$run\timeline.csv"){& "$PSScriptRoot\ReviewReport.ps1" -Run $run}
