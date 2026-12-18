param([string]$Game = '', [switch]$LiveReview,[switch]$Unified,[switch]$StandardOnly, [switch]$LoaderOnly, [switch]$WaitForExit, [switch]$CheckStartup, [string]$PracticeBuild, [switch]$PrepareOnly, [string]$ReviewId,[string]$World,[switch]$CampaignLauncher,[scriptblock]$ReviewCapture)
$ErrorActionPreference='Stop'
. "$PSScriptRoot\Runtime.ps1"
$package=Test-Path -LiteralPath "$PSScriptRoot\Genesis.package.json"
$steamLaunch=$false
if(!$Game){
    $preferred=if($package -and (Test-Path "$PSScriptRoot\game.txt")){(Get-Content -Raw -Encoding utf8 -LiteralPath "$PSScriptRoot\game.txt").Trim()}
    $Game=Find-GenesisGame -Preferred $preferred -Interactive:(!$PrepareOnly -and !$ReviewId)
}
$toolsRoot=Get-GenesisTools $PSScriptRoot
$eventsExe="$PSScriptRoot\build\unified\runtime\GenesisEvents.exe"
$nativeEvents=Test-Path -LiteralPath $eventsExe -PathType Leaf
if($package){
    Assert-GenesisRuntime
    if(!$nativeEvents){throw 'Missing GenesisEvents.exe. Repair Genesis.'}
    Assert-GenesisPackage $PSScriptRoot
    if(!$PrepareOnly -and !(Get-Process oriwotw -ErrorAction SilentlyContinue)){
        . "$PSScriptRoot\Updates.ps1"
        $installed=(Get-Content -Raw -Encoding utf8 -LiteralPath "$PSScriptRoot\Genesis.package.json"|ConvertFrom-Json).version
        if(Invoke-GenesisUpdateCheck $installed){return}
    }
    if($ReviewId -or $World -or $LoaderOnly -or $CheckStartup -or $StandardOnly -or $LiveReview){throw 'Use the development build for diagnostics.'}
    . "$PSScriptRoot\SteamLaunch.ps1"
    $steamLaunch=(Get-GenesisLaunchMode (Split-Path -Parent $PSScriptRoot)) -eq 'Steam'
    $CampaignLauncher=$true
}
# Ordinary launches and controller reviews share the same campaign-enabled DLL.
if($LoaderOnly -and ($PracticeBuild -or $World -or $CampaignLauncher -or $ReviewId)){throw 'LoaderOnly cannot start a campaign or review.'}
if(!$LoaderOnly -and !$CheckStartup){
    if(!$PracticeBuild){$PracticeBuild=Join-Path $PSScriptRoot 'Ember.json'}
    if(!$World -and !$ReviewId){$CampaignLauncher=$true}
}
$returnSlot=$null
$standardOptions=$null
if($LiveReview -and (!$ReviewId -or $World -or $LoaderOnly -or $StandardOnly -or $CampaignLauncher -or $CheckStartup)){
    throw 'Live review requires its own isolated review folder.'
}
$preload=$LiveReview -or ($CampaignLauncher -and !$ReviewId -and !$World -and !$StandardOnly -and !$CheckStartup)
if($preload -and (!(Test-Path -LiteralPath "$toolsRoot\seedgen.exe") -or (!$nativeEvents -and !(Test-Path "$PSScriptRoot\build\ipc-tools\zmq\__init__.py")))){
    if($LiveReview){throw 'Live review requires the Genesis seed tools and event receiver.'}
    Write-Warning 'Randomizer unavailable. Starting in standard mode.'
    $preload=$false
}
if($preload -and $CampaignLauncher -and !$ReviewId -and (Test-Path -LiteralPath "$PSScriptRoot\build\unified\runtime\GenesisPractice.dll" -PathType Leaf)){
    $Unified=$true
}
if($Unified -and !$preload){throw 'Unified mode requires the local world client and seed generator.'}
if($preload -or $World){Assert-GenesisTools $toolsRoot}
# Run one process at a time. The randomized client and the campaign list use separate save roots.
while($true){
if (Get-Process oriwotw -ErrorAction SilentlyContinue) { throw 'Close Ori first.' }
$runtime = Join-Path $PSScriptRoot 'build\phase1\runtime'
Assert-GenesisGame $Game
if($package){$runtime=Join-Path $PSScriptRoot 'build\unified\runtime'}
$profile=Get-Content -Raw -LiteralPath "$runtime\modloader_config.json" | ConvertFrom-Json
if ($profile.cpp.Count -ne 1 -or $profile.cpp[0] -cne 'Expansion.dll') {throw 'Expected expansion-only profile'}
foreach ($file in 'Modloader.dll','Expansion.dll','winhttp.dll') {
 if($steamLaunch -and $file -eq 'winhttp.dll'){continue}
 if (!(Test-Path -LiteralPath "$runtime\$file" -PathType Leaf)) { throw "Build missing $file" }
}
if ($PracticeBuild) {
    $sourceRuntime = $runtime
    if($Unified){
        $sourceRuntime=Join-Path $PSScriptRoot 'build\unified\runtime'
        foreach($file in 'Modloader.dll','GenesisPractice.dll','Core.dll','Randomizer.dll','winhttp.dll'){
            if($steamLaunch -and $file -eq 'winhttp.dll'){continue}
            if(!(Test-Path "$sourceRuntime\$file" -PathType Leaf)){throw "Run build-world.cmd first. Missing $file"}
        }
    }
    if($ReviewId -and $ReviewId -notmatch '^review-[0-9-]+$'){throw 'Invalid review folder'}
    # Save roots are independent of which client supplies the binaries.
    if($package){$runtime=Join-Path $env:LOCALAPPDATA 'Genesis\Profiles'}
    $runtime = Join-Path $runtime $(if($ReviewId){$ReviewId}else{'Practice'})
    if($preload -or ($World -and (!$ReviewId -or $ReviewCapture))){
        if(!$preload){
            if($World -notmatch '^[0-9]$'){throw 'Invalid campaign slot'}
            $World=Join-Path $runtime "Worlds\$World"
            if(!(Test-Path "$World\campaign.json")){throw 'Missing campaign settings'}
        }
        if($ReviewId -and !$LiveReview){$runtime=$World}
        else{
            foreach($n in 0..9){
                $dir=Join-Path $runtime "Worlds\$n\SandboxSaves"
                foreach($part in "$runtime\Worlds","$runtime\Worlds\$n",$dir){
                    if((Test-Path -LiteralPath $part) -and (Get-Item -LiteralPath $part).LinkType){throw 'Unexpected world directory link'}
                }
                $null=New-Item -ItemType Directory -Force -Path $dir
            }
            $runtime=Join-Path $runtime 'WorldSession'
            if((Test-Path $runtime) -and (Get-Item $runtime).LinkType){throw 'Unexpected session directory link'}
            foreach($name in 'source-request.txt','source-ready.txt'){
                if(Test-Path "$runtime\$name"){Rename-Item -LiteralPath "$runtime\$name" -NewName ("old-"+[guid]::NewGuid()+".txt")}
            }
        }
    }
    if (!(Test-Path -LiteralPath $runtime)) {New-Item -ItemType Directory -Path $runtime | Out-Null}
    if ((Get-Item -LiteralPath $runtime).LinkType) {throw 'Expected local practice directory'}
    foreach ($file in 'Modloader.dll','winhttp.dll','modloader_config.json','skills.json','Moonwell.png') {
        if($steamLaunch -and $file -eq 'winhttp.dll'){continue}
        Copy-Item -LiteralPath "$sourceRuntime\$file" -Destination $runtime
    }
    Copy-Item -LiteralPath "$sourceRuntime\GenesisPractice.dll" -Destination "$runtime\Expansion.dll"
}
if($preload -or $World){
    if($ReviewCapture -and $ReviewId){
        Set-Content "$runtime\review.flag" $ReviewId
        Set-Content "$runtime\world.flag" 'test'
    }
    if(!$PracticeBuild){throw 'World requires the campaign runtime'}
    if(!$nativeEvents){
        if(!(Test-Path "$PSScriptRoot\build\ipc-tools\zmq\__init__.py")){throw 'Install pyzmq as described in README before starting a randomized world.'}
        $python=(Get-Command python.exe -CommandType Application | Select-Object -First 1).Source
    }
    & "$PSScriptRoot\StageWorld.ps1" -Runtime $runtime -World $World -Preload:$preload -Unified:$Unified -ToolsRoot $toolsRoot
}
$saves=Join-Path $runtime 'SandboxSaves'
if (!(Test-Path -LiteralPath $saves)) {New-Item -ItemType Directory -Path $saves | Out-Null}
if ((Get-Item -LiteralPath $saves).LinkType) {throw 'Expected a local sandbox save directory'}
if($package){
    if($steamLaunch){
        $stage=$Game
        Initialize-GenesisSteamSession $runtime $toolsRoot
    }else{
        Set-Content -LiteralPath "$runtime\genesis.release" -Encoding ASCII -Value 'Genesis-Direct-1'
    }
}
if(!$steamLaunch){
$stage=Join-Path $PSScriptRoot 'play'
if (!(Test-Path -LiteralPath $stage)) {New-Item -ItemType Directory -Path $stage | Out-Null}
if ((Get-Item -LiteralPath $stage).LinkType) {throw 'Unexpected play directory link'}
$data=Join-Path $stage 'oriwotw_Data'
$target=(Resolve-Path -LiteralPath "$Game\oriwotw_Data").Path
if (!(Test-Path -LiteralPath $data)) {New-Item -ItemType Junction -Path $data -Target $target | Out-Null}
$link=Get-Item -LiteralPath $data
if ($link.LinkType -ne 'Junction' -or $link.Target[0] -ne $target -and $link.Target -ne $target) {throw 'Unexpected data location'}
foreach ($file in 'oriwotw.exe','GameAssembly.dll','UnityPlayer.dll','UnityCrashHandler64.exe','WinPixEventRuntime.dll','steam_appid.txt') {
 Copy-Item -LiteralPath "$Game\$file" -Destination $stage
}
Copy-Item -LiteralPath "$runtime\winhttp.dll" -Destination $stage
}
if (Test-Path "$runtime\Expansion.log") {Rename-Item -LiteralPath "$runtime\Expansion.log" -NewName ("Expansion-"+[guid]::NewGuid()+".log")}

if ($PracticeBuild) {
    $item = Get-Item -LiteralPath $PracticeBuild
    if ($item.Extension -ne '.json' -or $item.Length -gt 4096) {throw 'Expected a small Genesis JSON export'}
    $selection = Get-Content -Raw -LiteralPath $item.FullName | ConvertFrom-Json
    if ($selection.schema -ne 1 -or $selection.slots.Count -ne 4) {throw 'Invalid Genesis export'}
    $selection | Select-Object schema,slots,affinity,recovery | ConvertTo-Json | Set-Content -Encoding utf8 -LiteralPath "$runtime\practice.json"
}
if ($PrepareOnly) {
    return [pscustomobject]@{ Runtime=$runtime; Saves=$saves; StagedGame=$stage; SteamLaunch=$steamLaunch; SeedRoot=$toolsRoot; Unified=[bool]$Unified }
}
$oldSeedRoot=$env:GENESIS_SEED_ROOT
$oldPractice = $env:GENESIS_PRACTICE
$previous = $env:GENESIS_CHECK_STARTUP
$oldReturn=$env:GENESIS_RETURN_SLOT
$oldPreload=$env:GENESIS_LOBBY
$oldOptions=$env:GENESIS_STANDARD_OPTIONS
$oldWorld=$env:GENESIS_WORLD
$oldUnified=$env:GENESIS_UNIFIED
$oldShared=$env:GENESIS_SHARED_WORLD
$oldHandoff=$env:GENESIS_HANDOFF
$request=Join-Path $runtime 'next-world.txt'
if($CampaignLauncher -and (Test-Path -LiteralPath $request)){Rename-Item -LiteralPath $request -NewName ("old-request-"+[guid]::NewGuid()+".txt")}
try {
    $env:GENESIS_SEED_ROOT=$toolsRoot
    $env:GENESIS_UNIFIED=if($Unified){'1'}else{$null}
    $env:GENESIS_LOBBY=if($preload){'1'}else{$null}
    $env:GENESIS_STANDARD_OPTIONS=$standardOptions
    $env:GENESIS_RETURN_SLOT=$returnSlot
    $env:GENESIS_HANDOFF=if($CampaignLauncher){'1'}else{$null}
    $env:GENESIS_SHARED_WORLD=if($LiveReview -or (($preload -or $World) -and !$ReviewId)){'1'}else{$null}
    $env:GENESIS_WORLD=if($preload -or $World){'1'}else{$null}
    $env:GENESIS_PRACTICE = if ($PracticeBuild) {'1'} else {$null}
    if ($CheckStartup) { $env:GENESIS_CHECK_STARTUP='1' } else { $env:GENESIS_CHECK_STARTUP=$null }
    if($steamLaunch){$process=Start-GenesisSteamGame $Game $runtime $toolsRoot}
    else{$process = Start-Process -FilePath "$stage\oriwotw.exe" -WorkingDirectory $stage -ArgumentList ('-m "' + $runtime + '" -logFile "' + $stage + '\Unity.log"') -PassThru}
    if($preload -or $World){
        if($nativeEvents){
            $receiver=Start-Process -FilePath $eventsExe -WindowStyle Hidden -ArgumentList ($process.Id.ToString()+' "'+$runtime+'"') -PassThru -RedirectStandardOutput "$runtime\events.log" -RedirectStandardError "$runtime\events-error.log"
        }else{
            $receiver=Start-Process -FilePath $python -WindowStyle Hidden -ArgumentList ('-I "'+$PSScriptRoot+'\WorldEvents.py" '+$process.Id+' 0 "'+$runtime+'"') -PassThru -RedirectStandardOutput "$runtime\events.log" -RedirectStandardError "$runtime\events-error.log"
        }
    }
} finally {
    $env:GENESIS_SEED_ROOT=$oldSeedRoot
    $env:GENESIS_UNIFIED=$oldUnified
    $env:GENESIS_LOBBY=$oldPreload
    $env:GENESIS_STANDARD_OPTIONS=$oldOptions
    $env:GENESIS_RETURN_SLOT=$oldReturn
    $env:GENESIS_HANDOFF=$oldHandoff
    $env:GENESIS_SHARED_WORLD=$oldShared
    $env:GENESIS_WORLD=$oldWorld
    $env:GENESIS_PRACTICE=$oldPractice
    $env:GENESIS_CHECK_STARTUP=$previous
}
if($ReviewCapture -and $ReviewId){& $ReviewCapture $process $runtime}
else{$process | Select-Object Id,ProcessName}
if($CampaignLauncher){
    $process.WaitForExit()
    $route=& "$PSScriptRoot\CampaignRoute.ps1" -Runtime $runtime -FromWorld:($preload -or [bool]$World) -Review:([bool]$ReviewId)
    if(!$route){return}
    if($Unified){throw 'Unexpected restart request from the per-world client'}
    $preload=$false
    $standardOptions=$route.Options
    $World=$route.World
    $returnSlot=$route.ReturnSlot
    if($ReviewId){$CampaignLauncher=$false}
    continue
}
break
}
if ($WaitForExit -or $CheckStartup) {
    $process.WaitForExit()
    $events = @(Get-Content -LiteralPath "$runtime\Expansion.log" -ErrorAction SilentlyContinue)
    $result = [ordered]@{
        startupCheck = [bool]$CheckStartup
        processId = $process.Id
        endedUtc = [DateTime]::UtcNow.ToString('o')
        gameReady = $events -contains 'Genesis 0.1.0 GameReady'
        titleSubmitted = $events -contains 'Title screen label submitted'
        loaderShutdown = $events -contains 'Loader shutdown complete'
        exitCode = $process.ExitCode
        exitHex = '0x{0:X8}' -f $process.ExitCode
    }
    $result | ConvertTo-Json | Set-Content -LiteralPath "$runtime\last-session.json" -Encoding UTF8
    if ($result.exitCode -ne 0) { throw "Ori exited with $($result.exitHex). See $runtime\last-session.json" }
    if (!$result.gameReady -or !$result.titleSubmitted -or !$result.loaderShutdown) {
        throw "The expansion session was incomplete. See $runtime\last-session.json"
    }
}
