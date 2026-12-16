param([Parameter(Mandatory)][string]$Runtime,[string]$World,[switch]$Preload,[switch]$Unified)
$ErrorActionPreference='Stop'
$root=Join-Path $env:LOCALAPPDATA 'Programs\Ori and the Will of the Wisps Randomizer\randomizer'
if((Get-Content -Raw "$root\client.revision").Trim() -ne '39be8facb50032c96da73d99b735328b0ebab444'){throw 'Unsupported client revision'}
if((Get-Content -Raw "$root\seedgen.revision").Trim() -ne 'd94ecfc999eb0e16ffcbafac071ca13f6f0ee6b8'){throw 'Unsupported seed generator'}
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
    if(!(Test-Path "$Runtime\$folder")){Copy-Item -Recurse -LiteralPath "$root\$folder" -Destination $Runtime}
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
