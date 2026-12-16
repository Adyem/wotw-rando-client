param([switch]$PrepareOnly)
$ErrorActionPreference='Stop'
if(Get-Process oriwotw -ErrorAction SilentlyContinue){throw 'Close Ori before preparing a world preview.'}
$root=Join-Path $PSScriptRoot 'build\phase1\runtime'
$source=Join-Path $root 'Practice'
$id='review-'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff')
$run=Join-Path $root $id
$null=New-Item -ItemType Directory -Path $run
$checks=@{}
function Copy-PreviewFiles([string]$relative,[string[]]$patterns){
    $from=Join-Path $source $relative
    $to=Join-Path $run $relative
    $null=New-Item -ItemType Directory -Path $to -Force
    if(!(Test-Path -LiteralPath $from -PathType Container)){return}
    if((Get-Item -LiteralPath $from).LinkType){throw 'Expected a local save folder'}
    foreach($pattern in $patterns){
        foreach($file in Get-ChildItem -LiteralPath $from -Filter $pattern -File){
            if($file.LinkType){throw 'Unexpected save file link'}
            $checks[$file.FullName]=(Get-FileHash -LiteralPath $file.FullName).Hash
            Copy-Item -LiteralPath $file.FullName -Destination $to
            if((Get-FileHash -LiteralPath (Join-Path $to $file.Name)).Hash -ne $checks[$file.FullName]){throw 'Preview copy mismatch'}
        }
    }
}
Copy-PreviewFiles 'SandboxSaves' @('saveFile*.uberstate','talents-*.json')
foreach($n in 0..9){
    if(Test-Path -LiteralPath "$source\Worlds\$n\SandboxSaves\saveFile$n.uberstate"){
        Copy-PreviewFiles "Worlds\$n" @('world.wotwr','campaign.json','settings.json','rewards.json')
        Copy-PreviewFiles "Worlds\$n\SandboxSaves" @("saveFile$n*.uberstate","talents-$n-*.json")
    }
}
$checks | ConvertTo-Json | Set-Content -LiteralPath "$run\source-files.json"
Write-Output "Temporary preview saves in $run"
$tests=Join-Path $PSScriptRoot 'build\unified\runtime\GenesisTests.exe'
& $tests --list-worlds $run
if($LASTEXITCODE){throw 'Slot inspection failed'}
$old=$env:GENESIS_REVIEW
try{
    $env:GENESIS_REVIEW=$null
    $result=& "$PSScriptRoot\Play.ps1" -Unified -LiveReview -ReviewId $id -PracticeBuild "$PSScriptRoot\Ember.json" -PrepareOnly:$PrepareOnly
    if($PrepareOnly){
        if($result.Runtime -ne "$run\WorldSession"){throw 'Preview session is outside the copied save root'}
        foreach($dll in 'Core.dll','Randomizer.dll','Modloader.dll','Expansion.dll'){
            $built=if($dll -eq 'Expansion.dll'){'GenesisPractice.dll'}else{$dll}
            if((Get-FileHash "$run\WorldSession\$dll").Hash -ne (Get-FileHash "$PSScriptRoot\build\unified\runtime\$built").Hash){throw "Preview binary mismatch for $dll"}
        }
        Write-Output 'Verified the session folder and all four local client DLLs.'
    }
    else{
        $game=Get-Process -Id $result.Id -ErrorAction Stop
        $game.WaitForExit()
        if(Test-Path "$run\WorldSession\next-world.txt"){throw 'Unexpected request to restart Ori'}
    }
}finally{
    $env:GENESIS_REVIEW=$old
    foreach($file in $checks.Keys){
        if((Get-FileHash -LiteralPath $file).Hash -ne $checks[$file]){throw "Source changed during preview: $file"}
    }
}
