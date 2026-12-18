param([Parameter(Mandatory)][string]$Runtime,[string]$World,[switch]$Preload,[switch]$Unified,[string]$ToolsRoot)
$ErrorActionPreference='Stop'
. "$PSScriptRoot\Runtime.ps1"
$root=if($ToolsRoot){$ToolsRoot}else{Get-GenesisTools $PSScriptRoot}
Assert-GenesisTools $root
$utf=New-Object System.Text.UTF8Encoding($false)
if(!$Preload){
$seed=Join-Path $World 'world.wotwr'
if(!(Test-Path -LiteralPath $seed -PathType Leaf)){throw 'Missing generated world'}
}
foreach($file in 'Core.dll','Randomizer.dll','seedgen_interop.dll','areas.wotw','loc_data.csv','state_data.csv','VERSION','credits','controller_bindings.json','keyboard_bindings.json'){
    $bin=if($Unified -and $file -in 'Core.dll','Randomizer.dll'){Join-Path $PSScriptRoot 'build\unified\runtime'}else{$root}
    Copy-Item -LiteralPath "$bin\$file" -Destination $Runtime -ErrorAction Stop
}
foreach($folder in 'assets','headers','world_presets'){
    if(!(Test-Path -LiteralPath "$Runtime\$folder") -or (Test-Path "$PSScriptRoot\Genesis.package.json")){
        if((Test-Path -LiteralPath "$Runtime\$folder") -and (Get-Item -LiteralPath "$Runtime\$folder").LinkType){throw 'Unexpected runtime link'}
        Copy-Item -Recurse -Force -LiteralPath "$root\$folder" -Destination $Runtime
    }
}
if(!$Preload -and $Runtime -ne $World -and (Test-Path "$World\campaign.json")){Copy-Item -LiteralPath "$World\campaign.json" -Destination $Runtime}
$config=Get-Content -Raw "$Runtime\modloader_config.json" | ConvertFrom-Json
$config.cpp=@('Core.dll','Randomizer.dll','Expansion.dll')
[IO.File]::WriteAllText("$Runtime\modloader_config.json",($config | ConvertTo-Json -Depth 6),$utf)
if($Preload){
    [IO.File]::WriteAllText("$Runtime\.newgameseedsource",'empty',$utf)
    [IO.File]::WriteAllText("$Runtime\settings.json",'{}',$utf)
    return
}
[IO.File]::WriteAllText("$Runtime\.newgameseedsource",("file:"+$seed),$utf)
if($Runtime -ne $World -and (Test-Path "$World\settings.json")){Copy-Item -LiteralPath "$World\settings.json" -Destination $Runtime}
if(!(Test-Path "$Runtime\settings.json")){[IO.File]::WriteAllText("$Runtime\settings.json",'{}',$utf)}
