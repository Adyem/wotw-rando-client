param([int]$Slot=1,[string]$Videos="$env:USERPROFILE\Videos\Ori and the Will of the Wisps",[switch]$DryRun,[switch]$Retry,[switch]$TalentCheck,[switch]$ShopCheck,[switch]$SetupCheck,[switch]$WorldCheck,[switch]$GenerateCheck,[string]$GeneratedRun,[switch]$HandoffCheck,[string]$ResumeRun,[switch]$PickupCheck,[switch]$StandardCheck,[switch]$ArsenalCheck,[switch]$SentryCheck,[switch]$LiveCheck,[switch]$Unified)
if($Unified -and !$LiveCheck -and !$StandardCheck){throw 'Unified review requires -LiveCheck or -StandardCheck'}
if($LiveCheck){
    if($HandoffCheck -or $ResumeRun -or $WorldCheck -or $StandardCheck -or $GeneratedRun){throw 'Run the preloaded world check separately'}
    $GenerateCheck=$true
}
if($SentryCheck){$ArsenalCheck=$true}
if($ArsenalCheck -and ($StandardCheck -or $PickupCheck -or $SetupCheck -or $GenerateCheck -or $ResumeRun -or $HandoffCheck -or $WorldCheck -or $TalentCheck -or $ShopCheck -or $Retry)){throw 'Run the arsenal check separately'}
if($StandardCheck){
    if($GenerateCheck -or $ResumeRun -or $HandoffCheck){throw 'Run standard and randomized starts separately'}
    $SetupCheck=$true
}
if($PickupCheck -and ($SetupCheck -or $GenerateCheck -or $ResumeRun -or $HandoffCheck -or $WorldCheck -or $TalentCheck -or $ShopCheck -or $Retry)){throw 'Run the pickup check separately'}
if($ResumeRun){$HandoffCheck=$true}
if($HandoffCheck){$GenerateCheck=$true}
if($GenerateCheck){$SetupCheck=$true}
if($WorldCheck -and ($SetupCheck -or $ShopCheck -or $TalentCheck -or $Retry)){throw 'Run the world check separately'}
if($ShopCheck){$TalentCheck=$true}
if($SetupCheck -and ($TalentCheck -or $Retry)){throw 'Run the empty slot check separately.'}
$ErrorActionPreference='Stop'
$root=Join-Path $PSScriptRoot 'build\phase1\runtime'
$id='review-'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff')
$run=Join-Path $root $id
$source=Join-Path $root "Practice\SandboxSaves\saveFile$Slot.uberstate"
if($Slot -lt 0 -or $Slot -gt 9 -or !(Test-Path -LiteralPath $source -PathType Leaf)){throw 'Choose an existing practice slot.'}
if(!(Test-Path -LiteralPath $Videos -PathType Container)){throw 'Set -Videos to the existing ShadowPlay game folder.'}

if(!(Get-Process 'NVIDIA Overlay' -ErrorAction SilentlyContinue)){throw 'Enable the NVIDIA overlay first.'}
$settings=Get-Content -Raw -LiteralPath "$env:LOCALAPPDATA\NVIDIA Corporation\NVIDIA Overlay\ShareSettings.json"
if($settings -notmatch '"RecordToggle"\s*:\s*\[\s*18,\s*120\s*\]'){throw 'Expected ShadowPlay manual recording shortcut Alt+F9.'}
if(!(Get-Command ffprobe -ErrorAction SilentlyContinue)){throw 'Install ffprobe or add it to PATH before recording.'}
if(Get-Process oriwotw -ErrorAction SilentlyContinue){throw 'Close the previous game first.'}
Add-Type -Path "$PSScriptRoot\ReviewWindow.cs"
function Find-ReviewVideos { Get-ChildItem -LiteralPath $Videos -File -Filter '*.mp4' | Sort-Object LastWriteTime -Descending }
function Get-CaptureFiles {
    Get-ChildItem -LiteralPath (Split-Path -Parent $Videos) -Filter '*.mp4' -Recurse -File -ErrorAction Stop
}
function Test-VideoBusy($Path){
    try {
        $stream=[IO.File]::Open($Path,'Open','Read','Read')
        $stream.Dispose()
        return $false
    } catch {return $true}
}
function Assert-CaptureIdle {
    if(Get-Process 'HD-Player' -ErrorAction SilentlyContinue){throw 'ShadowPlay previously targeted BlueStacks. Close it before recording Ori.'}
    foreach($clip in Get-CaptureFiles){
        if(Test-VideoBusy $clip.FullName){throw "Video is in use. No recording shortcut sent. $($clip.FullName)"}
    }
}
function Invoke-ReviewCapture($proc,$run){
$resumed=$false
$timer=[Diagnostics.Stopwatch]::StartNew()
while(!(Test-Path "$run\ready.flag")){
    if($proc.HasExited -or (Test-Path "$run\done.txt") -or $timer.Elapsed.TotalSeconds -gt 145){
        Set-Content "$run\stop.flag" 'startup'
        throw "The copied slot was not ready. No recording started. See $run"
    }
    Start-Sleep -Milliseconds 250
}
try {Assert-CaptureIdle} catch {Set-Content "$run\stop.flag" 'busy';throw}
$before=@(Get-CaptureFiles | ForEach-Object FullName)
if([ReviewWindow]::Foreground() -ne $proc.Id){Set-Content "$run\stop.flag" 'focus';throw 'The game is not in front. Recording cancelled.'}
$toggle=$false
try {
    $started=Get-Date
    [ReviewWindow]::Toggle()
    Write-Output 'ShadowPlay start requested. Keep the game in front. Escape stops the test.'
    for($i=0;$i -lt 32;$i++){
        Start-Sleep -Milliseconds 250
        $capture=Find-ReviewVideos | Where-Object { $_.FullName -notin $before } | Select-Object -First 1
        if($capture){break}
    }
    if(!$capture){
        Set-Content "$run\stop.flag" 'no Ori recording'
        throw 'No new Ori recording detected. Check the NVIDIA overlay before retrying.'
    }
    $toggle=$true
    Start-Sleep -Seconds 2
    Set-Content "$run\record.flag" 'go'
    while(!(Test-Path "$run\done.txt")){
        if($proc.HasExited -or [ReviewWindow]::Foreground() -ne $proc.Id -or ((Get-Date)-$started).TotalSeconds -gt 240){
            Set-Content "$run\stop.flag" 'stopped'
            break
        }
        if(!$resumed -and (Test-Path "$run\resume-prompt.flag")){
            Start-Sleep -Milliseconds 2600
            if(!$proc.HasExited -and !(Test-Path "$run\done.txt") -and !(Test-Path "$run\stop.flag")){
                [ReviewWindow]::ContinueGame($proc.Id)
                $resumed=$true
            }
        }
        Start-Sleep -Milliseconds 200
    }
    if($TalentCheck){
        for($i=0;$i -lt 70;$i++){
            if($proc.HasExited -or [ReviewWindow]::Foreground() -ne $proc.Id -or (Test-Path "$run\stop.flag")){break}
            Start-Sleep -Milliseconds 200
            $resultFile=if($ShopCheck){'shop-result.txt'}else{'allocation-result.txt'}
            if((Test-Path (Join-Path $run $resultFile)) -and $i -ge 10){
                Start-Sleep -Milliseconds 1500
                break
            }
        }
    }
} finally {
    if($toggle -and (Test-VideoBusy $capture.FullName)){[ReviewWindow]::Toggle()}
}
Write-Output 'ShadowPlay stop requested.'
for($i=0;$i -lt 45;$i++){
    Start-Sleep -Seconds 1
    $file=Find-ReviewVideos | Where-Object { $_.FullName -eq $capture.FullName -and $_.Length -gt 10240 } | Select-Object -First 1
    if(!$file){continue}
    $seconds=& ffprobe -v quiet -show_entries format=duration -of default=nw=1:nk=1 $file.FullName
    if($LASTEXITCODE -eq 0 -and $seconds){break}
    $seconds=$null
}
if(!$file -or !$seconds){throw "No finalized ShadowPlay file detected. Check the overlay. Logs saved in $run"}
Copy-Item -LiteralPath $file.FullName -Destination "$run\review.mp4"
if((Get-FileHash -LiteralPath $source).Hash -ne $hash){throw 'Practice source changed during this run.'}
Write-Output "ShadowPlay original $($file.FullName)"
Write-Output "Video $run\review.mp4  ($seconds seconds)"

}
Assert-CaptureIdle
$profile=Join-Path $PSScriptRoot 'Ember.json'
if($DryRun){Write-Output "Ready. Source $source";return}
$null=New-Item -ItemType Directory -Path $run
$null=New-Item -ItemType Directory -Path "$run\SandboxSaves"
if(!$WorldCheck){Copy-Item -LiteralPath $source -Destination "$run\SandboxSaves\saveFile0.uberstate"}
$hash=(Get-FileHash -LiteralPath $source).Hash
$hash | Set-Content "$run\source.sha256"
Set-Content "$run\review.flag" $id
if($SentryCheck){Set-Content "$run\sentry.flag" 'live'}
if($ArsenalCheck){Set-Content "$run\arsenal.flag" 'weapon comparisons'}
if($TalentCheck){Set-Content "$run\talent.flag" 'recast and menu'}
if($ShopCheck){Set-Content "$run\shop.flag" "shop"}
if($GenerateCheck){Set-Content "$run\generate.flag" 'generate'}
if($SetupCheck){Set-Content "$run\setup.flag" 'empty slot'}
$world=''
if($WorldCheck){
    $world=Join-Path $root 'seed-check-0'
    if($GeneratedRun){
        if($GeneratedRun -notmatch '^review-[0-9-]+$'){throw 'Invalid run id'}
        $world=Join-Path $root "$GeneratedRun\Worlds\1"
        if(!(Test-Path "$world\campaign.json")){throw 'No generated campaign'}
    }
    $manifest=Get-Content -Raw "$world\rewards.json" | ConvertFrom-Json
    $fang=$manifest | Where-Object {$_.state -eq 97 -and $_.trigger -eq '18793|18395'}
    $slotReward=$manifest | Where-Object {$_.state -eq 73 -and $_.trigger -eq '28895|38049'}
    $point=$manifest | Where-Object {$_.state -eq 51 -and $_.trigger -eq '21786|22068'}
    if(!$fang -or !$slotReward -or !$point){throw 'Run GenesisTests.exe --seed-test with the matching build'}
    if(!$GeneratedRun){
        @{slot=1;seed=12345;elements=$true;talents=$true;difficulty=1;rewardVersion=3} | ConvertTo-Json | Set-Content "$run\campaign.json" -Encoding ASCII
    }
    Set-Content "$run\world.flag" 'test'
}
if($StandardCheck){Set-Content "$run\standard.flag" 'hard'}
if($PickupCheck){Set-Content "$run\pickups.flag" 'standard'}
if($Retry){Set-Content "$run\retry.flag" 'air5 and enemies'}
Write-Output "Run $run"
$old=$env:GENESIS_REVIEW
try {
    $env:GENESIS_REVIEW='1'
    if($LiveCheck -or ($Unified -and $StandardCheck)){
        $standardCopy=Join-Path $run 'SandboxSaves\saveFile0.uberstate'
        $originalHash=(Get-FileHash -LiteralPath $standardCopy).Hash
        $session=Join-Path $run 'WorldSession'
        $null=New-Item -ItemType Directory -Path $session
        $scenario=if($StandardCheck){'standard'}else{'generate'}
        foreach($flag in 'review','setup',$scenario){
            Copy-Item -LiteralPath "$run\$flag.flag" -Destination $session
        }
        $game=& "$PSScriptRoot\Play.ps1" -PracticeBuild $profile -ReviewId $id -LiveReview -Unified:$Unified
        $proc=Get-Process -Id $game.Id
        Invoke-ReviewCapture $proc $session
        if($proc.HasExited -or (Test-Path "$session\next-world.txt")){throw 'The game exited or requested a restart'}
        if($StandardCheck){
            if((Get-Content "$session\done.txt") -ne 'standard ready'){throw 'Standard world settings mismatch'}
            if((Get-FileHash -LiteralPath $standardCopy).Hash -cne $originalHash){throw 'Changed another slot'}
            if(!(Test-Path "$run\SandboxSaves\talents-1-*.json") -or (Test-Path "$run\Worlds\1\SandboxSaves\saveFile1.uberstate")){throw 'Wrong standard save folder'}
            $bytes=[IO.File]::ReadAllBytes("$run\SandboxSaves\saveFile1.uberstate")
            if([BitConverter]::ToInt32($bytes,0) -eq 1){throw 'Standard save contains randomizer metadata'}
            Write-Output "Verified standard save with the preloaded client in PID $($proc.Id)."
            return
        }
        if((Get-Content "$session\done.txt") -ne 'world ready'){throw 'Preloaded game did not verify the randomized rewards'}
        if((Get-Content "$session\source-request.txt") -cne (Get-Content "$session\source-ready.txt")){throw 'No matching seed acknowledgment'}
        if((Get-FileHash -LiteralPath $standardCopy).Hash -cne $originalHash -or (Test-Path "$run\Worlds\0\campaign.json")){throw 'Standard slot was not preserved'}
        foreach($name in 'Campaign.png','Map.png','Controls.png','World.png','review.mp4'){
            if(!(Test-Path "$session\$name" -PathType Leaf)){throw "Missing $name"}
        }
        $branch=Join-Path $run 'Worlds\1'
        $settings=Get-Content -Raw "$session\settings.json" | ConvertFrom-Json
        if(!$settings.Flags.EnableMinimap -or $settings.Values.CameraShakeIntensity -ne 0.95){throw 'Live preferences mismatch'}
        if(!(Test-Path "$branch\SandboxSaves\saveFile1.uberstate") -or !(Test-Path "$branch\SandboxSaves\talents-1-*.json") -or (Test-Path "$session\SandboxSaves\saveFile1.uberstate")){throw 'Wrong randomized save folder'}
        Write-Output "Verified the menu, live seed, client options and shuffled rewards in one process (PID $($proc.Id))."
        return
    }
    if($HandoffCheck){
        $branch="$run\Worlds\1"
        if($ResumeRun){
            if($ResumeRun -notmatch '^review-[0-9-]+$'){throw 'Invalid run id'}
            $prior="$root\$ResumeRun\Worlds\1"
            if(!(Test-Path "$prior\SandboxSaves\saveFile1.uberstate")){throw 'No randomized test save'}
            $null=New-Item -ItemType Directory -Path "$branch\SandboxSaves" -Force
            if(Test-Path "$prior\settings.json"){Copy-Item -LiteralPath "$prior\settings.json" -Destination $branch}
            foreach($file in 'campaign.json','world.wotwr','rewards.json'){
                Copy-Item -LiteralPath "$prior\$file" -Destination $branch
            }
            Copy-Item -LiteralPath "$prior\SandboxSaves\saveFile1.uberstate" -Destination "$branch\SandboxSaves"
            Get-ChildItem "$prior\SandboxSaves" -Filter 'talents-1-*.json' | Copy-Item -Destination "$branch\SandboxSaves"
            Set-Content "$branch\resume.flag" 'check'
        }
        $captureStage={
            param($gameProcess,$folder)
            Write-Output "Recording stage $folder PID $($gameProcess.Id)"
            Invoke-ReviewCapture $gameProcess $folder
            if(Test-Path "$folder\stop.flag"){throw 'Capture interrupted'}
            Set-Content "$folder\capture-complete.flag" 'closed'
        }
        & "$PSScriptRoot\Play.ps1" -PracticeBuild $profile -ReviewId $id -CampaignLauncher -ReviewCapture $captureStage
        $expected=if($ResumeRun){'resume ready'}else{'world ready'}
        if((Get-Content "$branch\done.txt") -ne $expected){throw 'Campaign launch failed'}
        Write-Output "Verified $expected"
        return
    }
    $game=& "$PSScriptRoot\Play.ps1" -PracticeBuild $profile -ReviewId $id -World $world
} finally {$env:GENESIS_REVIEW=$old}
$proc=Get-Process -Id $game.Id
Invoke-ReviewCapture $proc $run
if(!$SetupCheck -and !$WorldCheck){
    if(!(Test-Path "$run\NewGame.png") -or (Test-Path "$run\SandboxSaves\saveFile1.uberstate")){
        throw 'Expected the new journey options followed by Back with the empty slot unchanged.'
    }
    Write-Output 'Verified the new journey menu and returned to the copied save.'
}
if($ArsenalCheck){
    Get-Content "$run\timeline.csv" | Select-String ',result,|observed '
    if((Get-Content "$run\done.txt") -ne 'arsenal ready'){throw 'Missing native weapon effects. Review the timeline.'}
    return
}
if($PickupCheck){
    Get-Content "$run\timeline.csv" -Tail 4
    if((Get-Content "$run\done.txt") -ne 'all pickups'){throw 'Standard pickup check incomplete'}
    return
}
if($WorldCheck){
    if((Get-Content "$run\done.txt") -ne 'world ready'){throw 'Randomized world check failed'}
    Write-Output 'Randomizer world loaded'
    return
}
if($StandardCheck){
    if((Get-Content "$run\done.txt") -ne 'standard ready' -or !(Test-Path "$run\SandboxSaves\talents-1-*.json")){throw 'Standard game start failed'}
    Write-Output 'Verified standard start on Hard with talents and original weapons.'
    return
}
if($GenerateCheck){
    if((Get-Content "$run\done.txt") -ne 'generated' -or (Get-Content "$run\next-world.txt") -ne '1' -or !(Test-Path "$run\Worlds\1\campaign.json")){throw 'Menu seed generation failed'}
    $settings=Get-Content -Raw "$run\Worlds\1\settings.json" | ConvertFrom-Json
    if(!$settings.Flags.EnableMinimap -or $settings.Values.CameraShakeIntensity -ne 0.95){throw 'Missing per-world client settings'}
    Write-Output "Generated run $id"
    return
}
if($SetupCheck){
    if((Get-Content "$run\done.txt") -ne 'setup passed' -or !(Test-Path "$run\Campaign.png") -or (Test-Path "$run\SandboxSaves\saveFile1.uberstate")){throw 'Campaign check failed'}
    if(!(Test-Path "$run\Map.png") -or !(Test-Path "$run\Controls.png")){throw 'Missing map or controls screenshot'}
    Write-Output 'Campaign settings opened and cancelled without creating a save.'
    return
}
if($TalentCheck){
    Get-Content "$run\timeline.csv"
    if(@(Import-Csv "$run\timeline.csv" | Where-Object event -eq 'heal-complete').Count -ne 2){throw 'Recast failed'}
    if($ShopCheck){
        for($i=0;$i -lt 25 -and !(Test-Path "$run\shop-result.txt");$i++){Start-Sleep -Milliseconds 400}
        if(!(Test-Path "$run\shop-result.txt")){throw 'Shop timed out'}
        Get-Content "$run\shop-result.txt"
        if((Get-Content "$run\shop-result.txt") -ne 'pass'){throw 'Shop transaction failed'}
    }
    if(!$ShopCheck){
        if(!(Test-Path "$run\allocation-result.txt")){throw 'Controller allocation check timed out'}
        $result=Get-Content "$run\allocation-result.txt"
        if($result -ne 'pass'){throw "Talent navigation failed at $result"}
        foreach($screen in 'Allocated','Required','ArcBranch','SpikeBranch','TreeSelector','Offense','Utility','GeneralUtility','Movement','DoubleJump','GeneralMovement','Seeker'){
            if(!(Test-Path "$run\$screen.png")){throw "Missing $screen screenshot"}
        }
        Write-Output 'Verified allocation, blocked refund, successful refund, weapon branches and all four tabs.'
    }
    if(!(Get-ChildItem "$run\Genesis-*.png")){throw 'No menu screenshot'}
    return
}
if(Test-Path "$run\timeline.csv"){& "$PSScriptRoot\ReviewReport.ps1" -Run $run}
