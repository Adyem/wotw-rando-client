param([int]$Slot=1,[string]$Videos="$env:USERPROFILE\Videos\Ori and the Will of the Wisps",[switch]$DryRun,[switch]$Retry,[switch]$TalentCheck,[switch]$ShopCheck,[switch]$SetupCheck,[switch]$WorldCheck,[switch]$GenerateCheck,[string]$GeneratedRun,[switch]$HandoffCheck,[string]$ResumeRun,[switch]$PickupCheck,[switch]$StandardCheck,[switch]$ArsenalCheck,[switch]$SentryCheck,[switch]$BurstCheck,[switch]$BowCheck,[switch]$BowTargets,[switch]$RadiantCheck,[switch]$LiveCheck,[switch]$Unified,[string]$ProfilesRun,[switch]$SwitchCheck,[switch]$SecondSeed,[string]$SecondRun,[switch]$ShrineCheck,[switch]$VendorCheck,[switch]$SkullCheck)
if($SkullCheck){
    if($ProfilesRun -or $WorldCheck -or $LiveCheck -or $TalentCheck -or $ShopCheck -or $ShrineCheck){throw 'Run the skull scenario separately.'}
    $Unified=$true
    $StandardCheck=$true
}
if($VendorCheck -and (!$SwitchCheck -or $SecondRun)){throw 'Use -VendorCheck with -SwitchCheck and only the seed 12345 profile.'}
if($ShrineCheck){
    if($PickupCheck -or $ProfilesRun -or $LiveCheck){throw 'Run the shrine check separately'}
    $Unified=$true
    $PickupCheck=$true
}
if($SecondSeed -and (!$LiveCheck -or !$Unified -or $ProfilesRun)){throw 'Use -SecondSeed with -Unified -LiveCheck'}
if($SecondRun -and (!$SwitchCheck -or $SecondRun -notmatch '^review-[0-9-]+$' -or $SecondRun -eq $ProfilesRun)){throw 'Provide a different review with -SwitchCheck'}
if($SwitchCheck -and !$ProfilesRun){throw 'Use -SwitchCheck with -ProfilesRun'}
if($ProfilesRun){
    if($ProfilesRun -notmatch '^review-[0-9-]+$'){throw 'Invalid profile source'}
    $Unified=$true
}
if($Unified -and !$ProfilesRun -and !$LiveCheck -and !$StandardCheck -and !$BowTargets -and !$ShopCheck -and !$TalentCheck -and !$PickupCheck){throw 'Choose a unified world, pickup, talent, shop or bow target check'}
if($LiveCheck){
    if($HandoffCheck -or $ResumeRun -or $WorldCheck -or $StandardCheck -or $GeneratedRun){throw 'Run the preloaded world check separately'}
    $GenerateCheck=$true
}
if(@($BurstCheck,$BowCheck,$BowTargets,$SentryCheck,$RadiantCheck | Where-Object {$_}).Count -gt 1){throw 'Choose one comparison set'}
if($BowTargets -or $SentryCheck -or $BurstCheck -or $RadiantCheck -or $BowCheck){$ArsenalCheck=$true}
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
$resumed=$null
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
        if(Test-Path "$run\resume-prompt.flag"){
            $prompt=Get-Content -Raw -LiteralPath "$run\resume-prompt.flag"
            if(!$prompt -or $prompt -eq $resumed){Start-Sleep -Milliseconds 200;continue}
            Start-Sleep -Milliseconds 2600
            if(!$proc.HasExited -and !(Test-Path "$run\done.txt") -and !(Test-Path "$run\stop.flag")){
                [ReviewWindow]::ContinueGame($proc.Id)
                $resumed=$prompt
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
if($SecondRun){
    . "$PSScriptRoot\SwitchPreferences.ps1"
    $secondSettings=Get-SecondProfileSettings "$root\$ProfilesRun\Worlds\1" "$root\$SecondRun\Worlds\1"
}
if($DryRun){Write-Output "Ready. Source $source";return}
$null=New-Item -ItemType Directory -Path $run
$null=New-Item -ItemType Directory -Path "$run\SandboxSaves"
if(!$WorldCheck){Copy-Item -LiteralPath $source -Destination "$run\SandboxSaves\saveFile0.uberstate"}
$hash=(Get-FileHash -LiteralPath $source).Hash
$hash | Set-Content "$run\source.sha256"
Set-Content "$run\review.flag" $id
if($RadiantCheck){Set-Content "$run\radiant.flag" 'Gold comparison'}
if($BowTargets){Set-Content "$run\bow-targets.flag" 'Spirit Arc encounters'}
if($BowCheck){Set-Content "$run\bow.flag" 'Spirit Arc'}
if($BurstCheck){Set-Content "$run\burst.flag" 'Light Burst'}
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
    $v4=if($GeneratedRun){(Get-Content -Raw "$world\campaign.json" | ConvertFrom-Json).rewardVersion -ge 4}else{$true}
    if($v4){
        $fang=$manifest | Where-Object {$_.state -eq 97 -and $_.trigger -eq '24922|47244'}
        $slotReward=$manifest | Where-Object {$_.state -eq 76 -and $_.trigger -eq '28895|22382'}
        if(!($manifest | Where-Object {$_.state -eq 49 -and $_.trigger -eq '58674|43033'})){throw 'Missing Dusk Burst placement'}
    }else{
    $fang=$manifest | Where-Object {$_.state -eq 97 -and $_.trigger -eq '18793|18395'}
    $slotReward=$manifest | Where-Object {$_.state -eq 73 -and $_.trigger -eq '28895|38049'}
    }
    $point=$manifest | Where-Object {$_.state -eq 51 -and $_.trigger -eq '21786|22068'}
    if(!$fang -or !$slotReward -or !$point){throw 'Run GenesisTests.exe --seed-test with the matching build'}
    if(!$GeneratedRun){
        @{slot=1;seed=12345;elements=$true;talents=$true;difficulty=1;rewardVersion=4} | ConvertTo-Json | Set-Content "$run\campaign.json" -Encoding ASCII
    }
    Set-Content "$run\world.flag" 'test'
}
if($StandardCheck){Set-Content "$run\standard.flag" 'hard'}
if($PickupCheck){Set-Content "$run\pickups.flag" 'standard'}
if($ShrineCheck){Set-Content "$run\shrines.flag" 'reward callbacks'}
if($Retry){Set-Content "$run\retry.flag" 'air5 and enemies'}
Write-Output "Run $run"
$old=$env:GENESIS_REVIEW
try {
    $env:GENESIS_REVIEW='1'
    if($ProfilesRun){
        $prior="$root\$ProfilesRun\Worlds\1"
        $session="$run\WorldSession"
        $branch="$run\Worlds\1"
        $null=New-Item -ItemType Directory -Path $session,"$branch\SandboxSaves" -Force
        foreach($file in 'campaign.json','settings.json','world.wotwr','rewards.json'){
            Copy-Item -LiteralPath "$prior\$file" -Destination $branch
        }
        Copy-Item -LiteralPath "$prior\SandboxSaves\saveFile1.uberstate" -Destination "$branch\SandboxSaves"
        Get-ChildItem "$prior\SandboxSaves" -Filter 'talents-1-*.json' | Copy-Item -Destination "$branch\SandboxSaves"
        Copy-Item "$run\review.flag" $session
        Set-Content "$session\profiles.flag" 'existing slots'
        if($SecondRun){
            $other="$root\$SecondRun\Worlds\1"
            $target="$run\Worlds\2"
            $metadata=Get-Content -Raw "$other\campaign.json" | ConvertFrom-Json
            if($metadata.seed -ne 67897 -or $metadata.talents -or $metadata.difficulty -ne 2){throw 'Expected the Hard second-seed fixture'}
            $null=New-Item -ItemType Directory -Path "$target\SandboxSaves" -Force
            $metadata.slot=2
            $metadata | ConvertTo-Json | Set-Content "$target\campaign.json" -Encoding ASCII
            Set-Content -LiteralPath "$target\settings.json" -Value $secondSettings -Encoding ASCII
            foreach($file in 'world.wotwr','rewards.json'){
                Copy-Item -LiteralPath "$other\$file" -Destination $target
            }
            Copy-Item "$other\SandboxSaves\saveFile1.uberstate" "$target\SandboxSaves\saveFile2.uberstate"
            Get-ChildItem "$other\SandboxSaves" -Filter 'talents-1-*.json' | ForEach-Object {
                Copy-Item -LiteralPath $_.FullName -Destination (Join-Path "$target\SandboxSaves" ($_.Name -replace '^talents-1-','talents-2-'))
            }
            Set-Content "$session\second-seed.flag" 'compare'
        }
        if($SwitchCheck){Set-Content "$session\switch.flag" 'play both'}
        if($VendorCheck){
            $seedLines=Get-Content -LiteralPath "$branch\world.wotwr" -Encoding UTF8
            $prices=@($seedLines -cmatch '^3\|1\|8\|2\|102\|int\|[0-9]+$')
            if($prices.Count -ne 1 -or $seedLines -cnotcontains '2|2|8|9|92|int|1' -or
                $seedLines -cnotcontains '2|2|6|Radiant Hammer'){
                throw 'Expected the seed 12345 Radiant Hammer placement and one Twillen price.'
            }
            $price=[int]($prices[0].Split('|')[-1])
            if($price -le 0 -or $price -gt 10000){throw 'Twillen price outside the practice wallet range.'}
            $details=@($seedLines -cmatch '^3\|1\|17\|2\|2\|2\|')
            if(!$details.Count){
                Write-Warning 'Older seed without a shop description. This recording checks the purchase only.'
            }elseif($details.Count -ne 1 -or $details[0] -cnotmatch '\|Radiant Hammer for Spirit Smash\..*2\.5x'){
                throw 'Unexpected Radiant Hammer shop description.'
            }else{
                Write-Output 'Seed includes Radiant Hammer details. Inspect TwillenRandom.png for text fit.'
            }
            Set-Content -LiteralPath "$session\vendor.flag" -Value $price -Encoding ASCII
        }
        $expected=if($VendorCheck){'vendor ready'}elseif($SwitchCheck){'switches ready'}else{'profiles ready'}
        $game=& "$PSScriptRoot\Play.ps1" -PracticeBuild $profile -ReviewId $id -LiveReview -Unified
        $proc=Get-Process -Id $game.Id
        Invoke-ReviewCapture $proc $session
        if($proc.HasExited){throw 'The game exited during the profile check.'}
        if(Test-Path "$session\next-world.txt"){throw 'The profile check requested a game restart.'}
        $actual=Get-Content "$session\done.txt" -Raw -ErrorAction SilentlyContinue
        if(!$actual){throw "No profile result in $session"}
        if($actual.Trim() -ne $expected){throw "Expected '$expected', received '$($actual.Trim())'. See $session\modloader_log.csv"}
        if(Select-String -Quiet -SimpleMatch 'Campaign options slot' -LiteralPath "$session\modloader_log.csv"){
            throw 'An occupied slot opened new game settings during the profile check.'
        }
        foreach($file in 'Slots.png','Continue0.png','Continue1.png'){
            if(!(Test-Path "$session\$file")){throw "Missing $file"}
        }
        if($VendorCheck){
            if(!(Test-Path "$session\TwillenRandom.png")){throw 'Missing randomized shop screenshot'}
            Write-Output 'Verified Radiant Hammer purchase in the copied randomized world.'
        }elseif($SecondRun){
            if(!(Test-Path "$session\Continue2.png")){throw 'Missing second world screenshot'}
            & "$PSScriptRoot\CheckWorldCopies.ps1" -Run $run -FirstWorld $prior -SecondWorld $other
            Write-Output "Played vanilla, 12345, 67897, 12345, 67897 and vanilla in PID $($proc.Id)."
        }elseif($SwitchCheck){Write-Output "Played vanilla, randomized and vanilla again in PID $($proc.Id)."}
        else{Write-Output "Both Continue screens opened in PID $($proc.Id)."}
        return
    }
    if($LiveCheck -or ($Unified -and $StandardCheck)){
        $standardCopy=Join-Path $run 'SandboxSaves\saveFile0.uberstate'
        $originalHash=(Get-FileHash -LiteralPath $standardCopy).Hash
        $session=Join-Path $run 'WorldSession'
        $null=New-Item -ItemType Directory -Path $session
        $scenario=if($StandardCheck){'standard'}else{'generate'}
        if($SkullCheck){Set-Content "$session\skulls.flag" 'stack and reload'}
        if($SecondSeed){Set-Content "$session\second-seed.flag" 'generate'}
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
            if($SkullCheck){
                foreach($name in 'SkullSetup.png','SkullDebug.png','Continue1.png','review.mp4'){
                    if(!(Test-Path -LiteralPath "$session\$name")){throw "Missing $name"}
                }
                $progress=@(Get-ChildItem -LiteralPath "$run\SandboxSaves" -Filter 'talents-1-*.json')
                if($progress.Count -ne 1 -or (Get-Content -Raw -LiteralPath $progress[0].FullName | ConvertFrom-Json).skulls -ne 6){
                    throw 'Expected Wrath and Famine on the disposable standard world'
                }
                if(!(Select-String -Quiet -SimpleMatch 'skull overrides restored' -LiteralPath "$session\modloader_log.csv")){
                    throw 'Missing live skull reload'
                }
                foreach($mode in 'Easy','Normal','Hard'){
                    if(!(Select-String -Quiet -SimpleMatch "Difficulty table $mode dealt" -LiteralPath "$session\modloader_log.csv")){
                        throw "Missing $mode balance settings from the skull debugger"
                    }
                }
                Write-Output 'Verified stacked skulls, debugger changes and Continue in one process.'
            }
            Write-Output "Verified standard save with the preloaded client in PID $($proc.Id)."
            return
        }
        if((Get-Content "$session\done.txt") -ne 'world ready'){throw 'Preloaded game did not verify the randomized rewards'}
        if($Unified){
            foreach($event in 'conflicting start blocked before generation','conflicting settings corrected'){
                if(!(Select-String -Quiet -SimpleMatch $event -LiteralPath "$session\modloader_log.csv")){throw "Missing $event"}
            }
            if(!(Test-Path "$session\Conflict.png")){throw 'Missing conflicting settings screenshot'}
        }
        if((Get-Content "$session\source-request.txt") -cne (Get-Content "$session\source-ready.txt")){throw 'No matching seed acknowledgment'}
        if((Get-FileHash -LiteralPath $standardCopy).Hash -cne $originalHash -or (Test-Path "$run\Worlds\0\campaign.json")){throw 'Standard slot was not preserved'}
        foreach($name in 'Campaign.png','Map.png','Controls.png','World.png','review.mp4'){
            if(!(Test-Path "$session\$name" -PathType Leaf)){throw "Missing $name"}
        }
        $branch=Join-Path $run 'Worlds\1'
        $settings=Get-Content -Raw "$session\settings.json" | ConvertFrom-Json
        if($SecondSeed){
            if($settings.Flags.EnableMinimap -or $settings.Values.CameraShakeIntensity -ne 0.65){throw 'Second seed preferences mismatch'}
        }elseif(!$settings.Flags.EnableMinimap -or $settings.Values.CameraShakeIntensity -ne 0.95){throw 'Live preferences mismatch'}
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
        if($ResumeRun){
            Copy-Item "$run\review.flag" $branch
            Set-Content "$branch\world.flag" 'resume'
            & "$PSScriptRoot\Play.ps1" -PracticeBuild $profile -ReviewId $id -World 1 -ReviewCapture $captureStage
        }else{
            & "$PSScriptRoot\Play.ps1" -PracticeBuild $profile -ReviewId $id -CampaignLauncher -ReviewCapture $captureStage
        }
        $expected=if($ResumeRun){'resume ready'}else{'world ready'}
        if((Get-Content "$branch\done.txt") -ne $expected){throw 'Campaign launch failed'}
        Write-Output "Verified $expected"
        return
    }
    if($Unified -and ($BowTargets -or $TalentCheck -or $PickupCheck)){
        $session=Join-Path $run 'WorldSession'
        $null=New-Item -ItemType Directory -Path $session
        $flags=if($BowTargets){'review','arsenal','bow-targets'}elseif($ShopCheck){'review','talent','shop'}elseif($PickupCheck){'review','pickups'}else{'review','talent'}
        if($ShrineCheck){$flags+='shrines'}
        foreach($flag in $flags){
            Copy-Item -LiteralPath "$run\$flag.flag" -Destination $session
        }
        $game=& "$PSScriptRoot\Play.ps1" -PracticeBuild $profile -ReviewId $id -LiveReview -Unified
    }else{
        $session=$run
        $game=& "$PSScriptRoot\Play.ps1" -PracticeBuild $profile -ReviewId $id -World $world
    }
} finally {$env:GENESIS_REVIEW=$old}
$proc=Get-Process -Id $game.Id
Invoke-ReviewCapture $proc $session
if(!$SetupCheck -and !$WorldCheck -and !$StandardCheck -and !$GenerateCheck){
    if(!(Test-Path "$session\Continue0.png") -or (Select-String -Quiet -SimpleMatch "Campaign options slot" -LiteralPath "$session\modloader_log.csv") -or (Test-Path "$run\SandboxSaves\saveFile1.uberstate") -or (Test-Path "$run\Worlds\1\SandboxSaves\saveFile1.uberstate")){
        throw 'Expected Continue on the copied world without opening new game settings.'
    }
    Write-Output 'Verified direct Continue on the copied save.'
}
if($ArsenalCheck){
    Get-Content "$session\timeline.csv" | Select-String ',result,|observed |seal before|target removed'
    if((Get-Content "$session\done.txt") -ne 'arsenal ready'){throw 'Missing native weapon effects. Review the timeline.'}
    if($BowTargets){
        & python.exe -E -B "$PSScriptRoot\CombatReport.py" "$session\combat.csv"
        if($LASTEXITCODE -ne 0){throw 'Bow target measurements failed. Inspect combat.csv.'}
    }
    return
}
if($PickupCheck){
    Get-Content "$session\timeline.csv" -Tail 4
    if($ShrineCheck){
        if((Get-Content "$session\done.txt") -ne 'shrines ready'){throw 'Combat shrine check incomplete'}
        $progress=Get-Content -Raw "$run\SandboxSaves\talents-0-*.json" | ConvertFrom-Json
        if($progress.shrines.Count -ne 5 -or $progress.pickups.Count -ne 1 -or $progress.profile -ne 0){throw 'Build save mismatch'}
        Write-Output 'Verified five separate rewards, duplicate handling, and six restored builds.'
        return
    }
    if((Get-Content "$session\done.txt") -ne 'all pickups'){throw 'Standard pickup check incomplete'}
    $files=@(Get-ChildItem "$run\SandboxSaves" -Filter 'talents-0-*.json' -File)
    if($files.Count -ne 1){throw 'Expected one standard progress file'}
    $data=Get-Content -Raw -LiteralPath $files[0].FullName | ConvertFrom-Json
    if(!$data.enabled -or $data.randomized -or @($data.pickups | Sort-Object -Unique).Count -ne 22){throw 'Saved talent points mismatch'}
    Write-Output 'All 22 pickups granted one point each. Progress reloaded without the original shards.'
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
    $run=$session
    Get-Content "$run\timeline.csv"
    $events=@(Import-Csv "$run\timeline.csv" | Where-Object { $_.event -in 'cast','recast-press','heal-complete','wheel-buffered' })
    if(($events.event -join ',') -ne 'cast,recast-press,heal-complete,wheel-buffered,cast,heal-complete,cast,heal-complete'){
        throw "Unexpected Regenerate input or animation order in $run\timeline.csv"
    }
    $culture=[Globalization.CultureInfo]::InvariantCulture
    $delay=[double]::Parse($events[4].seconds,$culture)-[double]::Parse($events[2].seconds,$culture)
    if($delay -lt 0 -or $delay -gt .15){throw "Buffered recast delayed by $delay seconds"}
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
