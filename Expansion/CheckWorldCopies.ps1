param(
    [Parameter(Mandatory)][string]$Run,
    [Parameter(Mandatory)][string]$FirstWorld,
    [Parameter(Mandatory)][string]$SecondWorld
)
$ErrorActionPreference='Stop'
# These visits only load and return to title. No checkpoint is expected.
foreach($slot in 1,2){
    $source=if($slot -eq 1){$FirstWorld}else{$SecondWorld}
    $copy="$Run\Worlds\$slot"
    $progress=@(Get-ChildItem -LiteralPath "$source\SandboxSaves" -Filter 'talents-1-*.json' -File)
    if($progress.Count -ne 1){throw "Expected one progress file in $source"}
    $files=@('world.wotwr','settings.json','rewards.json','SandboxSaves\saveFile1.uberstate',"SandboxSaves\$($progress[0].Name)")
    foreach($file in $files){
        $other=$file.Replace('saveFile1.',"saveFile$slot.").Replace('talents-1-', "talents-$slot-")
        if($slot -eq 2 -and $file -eq 'settings.json'){
            . "$PSScriptRoot\SwitchPreferences.ps1"
            $expectedSettings=Get-SecondProfileSettings $FirstWorld $SecondWorld
            if((Get-Content -Raw -LiteralPath "$copy\$file") -cne ($expectedSettings + [Environment]::NewLine)){
                throw 'Slot 2 changed its test preferences during the switch check'
            }
            continue
        }
        $before=(Get-FileHash -LiteralPath "$source\$file").Hash
        $after=(Get-FileHash -LiteralPath "$copy\$other").Hash
        if(!$before -or $before -ne $after){throw "Slot $slot changed $other during the switch check"}
    }
    $expected=Get-Content -Raw -LiteralPath "$source\campaign.json" | ConvertFrom-Json
    $expected.slot=$slot
    $actual=Get-Content -Raw -LiteralPath "$copy\campaign.json" | ConvertFrom-Json
    if(($expected | ConvertTo-Json -Compress) -cne ($actual | ConvertTo-Json -Compress)){throw "Slot $slot campaign mismatch"}
    Write-Output "Slot $slot retained its seed, settings, reward table, save, progress and campaign."
}
$defaults=Get-Content -Raw -LiteralPath "$Run\WorldSession\settings.json" | ConvertFrom-Json
if(($defaults | ConvertTo-Json -Compress) -ne '{}'){throw 'Final vanilla visit retained randomized settings'}
