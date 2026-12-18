# Offline only. Work on an isolated copy of the installer payload and a mock Steam profile.
param([string]$Archive="$PSScriptRoot\..\build\packaging\WotwRando-4.45.2.tar.gz")
$ErrorActionPreference='Stop'
if(!(Test-Path -LiteralPath $Archive)){throw 'Place the verified 4.45.2 community archive in build\packaging for offline testing.'}
$root=Join-Path $PSScriptRoot '..\build\packaging'
$test=Join-Path (Resolve-Path $root) ('test-'+[guid]::NewGuid())
$payload=Join-Path $test 'package'
Add-Type -AssemblyName System.IO.Compression.FileSystem
[IO.Compression.ZipFile]::ExtractToDirectory("$root\Genesis.zip",$payload)
. "$payload\Deployment.ps1"
function Assert-Check($ok,$msg){if(!$ok){throw $msg}}
. "$payload\app\Updates.ps1"
$installed=(Get-Content -Raw "$payload\app\Genesis.package.json"|ConvertFrom-Json).version
$setup="$root\Genesis-$installed-Setup.exe"
$hash=(Get-FileHash -LiteralPath $setup).Hash
$future="$([version]::Parse($installed).Major+1).0.0.0"
$index=@{schema=1;stable=@{version=$future;sha256=$hash;uri='https://invalid.example/other.exe'}}
$json=ConvertTo-Json $index
$offer=Get-GenesisUpdate $json $installed
Assert-Check ($offer.Uri -ceq "https://github.com/Adyem/wotw-rando-client/releases/download/genesis-v$future/Genesis-$future-Setup.exe") 'Unexpected update URL'
Assert-Check (Test-GenesisDownload ([IO.File]::ReadAllBytes($setup)) $offer.Hash) 'Valid test installer hash rejected'
Assert-Check (!(Test-GenesisDownload ([byte[]](77,90,1)) $offer.Hash)) 'Corrupt update accepted'
Assert-Check (!(Get-GenesisUpdate $json $future)) 'Current release prompted for an update'
Assert-Check (!(Get-GenesisUpdate $json '99999.0.0.0')) 'Downgrade offered'
foreach($invalid in '', '{', '{"schema":1,"stable":null}', $json.Replace($future,'../other'),$json.Replace($hash,'bad'),('x'*8193)){
    Assert-Check (!(Get-GenesisUpdate $invalid $installed)) 'Invalid update metadata accepted'
}
Write-Output 'Verified release checks, version order, URL and installer hashes without downloading or launching.'
Assert-GenesisRuntime
$fixture=Join-Path $test 'Runtime fixture'
$null=New-Item -ItemType Directory -Path $fixture
foreach($dll in 'msvcp140.dll','msvcp140_atomic_wait.dll','vcruntime140.dll','vcruntime140_1.dll'){
    $problem=''
    try { Assert-GenesisRuntime $fixture } catch { $problem=$_.Exception.Message }
    Assert-Check ($problem.Contains($dll) -and $problem.Contains('vc_redist.x64.exe')) "No repair guidance for missing $dll"
    Copy-Item -LiteralPath (Join-Path ([Environment]::SystemDirectory) $dll) -Destination $fixture
}
Assert-GenesisRuntime $fixture
Set-Content -LiteralPath "$fixture\vcruntime140_1.dll" -Value 'invalid test runtime'
$problem=''
try { Assert-GenesisRuntime $fixture } catch { $problem=$_.Exception.Message }
Assert-Check ($problem.Contains('vcruntime140_1.dll')) 'Invalid runtime accepted'
Write-Output 'Verified four missing x64 runtime cases and an invalid DLL.'
$actual=Find-GenesisGame
$mock=Join-Path $test 'Mock Steam'
$lib=Join-Path $test 'Other library'
$null=New-Item -ItemType Directory -Force -Path "$mock\steamapps","$lib\steamapps\common\Test Game\oriwotw_Data"
Set-Content "$mock\steamapps\libraryfolders.vdf" ('"path" "'+$lib.Replace('\','\\')+'"')
Set-Content "$lib\steamapps\appmanifest_1057090.acf" '"installdir" "Test Game"'
Set-Content "$lib\steamapps\common\Test Game\oriwotw.exe" 'fixture'
Assert-Check ((Find-GenesisGame $mock) -eq "$lib\steamapps\common\Test Game") 'Library lookup failed'
$failed=$false
try{Assert-GenesisGame (Find-GenesisGame $mock)}catch{$failed=$true}
Assert-Check $failed 'Unsupported game accepted'
$vdf="$mock\localconfig.vdf"
$tab=[string][char]9;$lf=[string][char]10
$raw=$tab+'"1057090"'+$lf+$tab+'{'+$lf+$tab+$tab+'"LastPlayed" "10"'+$lf+$tab+'}'+$lf
[IO.File]::WriteAllText($vdf,$raw)
$homeDir=Join-Path $test 'Install with spaces'
$entry="$homeDir\current\SteamEntry.ps1"
Set-GenesisSteamOption $vdf $entry -OfflineFixture
Set-GenesisSteamOption $vdf $entry -OfflineFixture
Assert-Check (([regex]::Matches([IO.File]::ReadAllText($vdf),'%command%')).Count -eq 1) 'Duplicate launch options'
Set-GenesisSteamOption $vdf $entry -Remove -OfflineFixture
Assert-Check ([IO.File]::ReadAllText($vdf) -ceq $raw) 'Did not restore original Steam configuration'
$custom=$raw.Replace('LastPlayed','LaunchOptions')
[IO.File]::WriteAllText($vdf,$custom)
$failed=$false
try{Set-GenesisSteamOption $vdf $entry -OfflineFixture}catch{$failed=$true}
Assert-Check ($failed -and [IO.File]::ReadAllText($vdf) -ceq $custom) 'Custom launch option overwritten'
$env:LOCALAPPDATA="$test\Local"
$env:GENESIS_SEED_ROOT="$test\missing developer installation"
Install-GenesisApp $homeDir $actual $Archive
Write-Output 'Verified installer dependencies, alternate library, game compatibility and reversible Steam configuration.'
$prepared=& "$homeDir\current\Play.ps1" -Game $actual -PrepareOnly
Assert-Check ($prepared.Runtime -eq "$test\Local\Genesis\Profiles\Practice\WorldSession") 'Incorrect save root'
Assert-Check (Test-Path -LiteralPath "$($prepared.Runtime)\Core.dll") 'Missing combined client'
$save=Join-Path $prepared.Saves 'existing.txt'
Set-Content -LiteralPath $save -Value 'preserve'
$exe=Join-Path $PSScriptRoot '..\build\unified\runtime\GenesisTests.exe'
Assert-Check ($prepared.StagedGame -eq $actual) 'Release should use the Steam game'
Assert-Check ($prepared.SteamLaunch -and !(Test-Path "$homeDir\current\play")) 'Steam should not stage a game copy'
foreach($part in 'Injector.exe','InjectLoader.dll','seedgen.exe','seedgen.revision'){
    Assert-Check ((Get-FileHash "$($prepared.Runtime)\$part").Hash -eq (Get-FileHash "$homeDir\current\tools\$part").Hash) "Incorrect release file $part"
}
& $exe --release-profile $prepared.Runtime
if($LASTEXITCODE){throw 'Steam profile did not select the local save root'}
function Test-GenesisWorldTools($plan,[string]$mode){
    Assert-Check ($plan.Unified -and $plan.SeedRoot -eq "$homeDir\current\tools") "Unexpected $mode generator configuration"
    $folder=Join-Path $test "$mode worlds"
    $null=New-Item -ItemType Directory -Path $folder
    $previousRoot=$env:GENESIS_SEED_ROOT
    Push-Location $folder
    try{
        $env:GENESIS_SEED_ROOT=if($plan.SteamLaunch){$plan.Runtime}else{$plan.SeedRoot}
        & $exe --seed-test
        if($LASTEXITCODE){throw "$mode generator failed"}
        & python -B "$PSScriptRoot\..\MenuCatalogTests.py" $exe
        if($LASTEXITCODE){throw "$mode menu and generator disagree"}
        & python -B "$PSScriptRoot\..\ReachabilityTests.py" $folder
        if($LASTEXITCODE){throw "$mode generator failed reachability verification"}
        & $exe --world-isolation
        if($LASTEXITCODE){throw "$mode seed switching failed"}
    }finally{
        $env:GENESIS_SEED_ROOT=$previousRoot
        Pop-Location
    }
    Write-Output "Verified $mode worlds with the packaged tools."
}
Test-GenesisWorldTools $prepared Steam
Set-GenesisLaunchMode $homeDir Direct
$direct=& "$homeDir\current\Play.ps1" -Game $actual -PrepareOnly
Assert-Check (!$direct.SteamLaunch -and $direct.StagedGame -eq "$homeDir\current\play") 'Direct launch selected wrong game'
Assert-Check ((Test-Path "$($direct.StagedGame)\winhttp.dll") -and (Get-Content "$($direct.Runtime)\genesis.release") -eq 'Genesis-Direct-1') 'Direct loader missing'
Assert-Check ($direct.Saves -eq $prepared.Saves -and (Get-Content $save) -eq 'preserve') 'Direct mode lost profile'
Test-GenesisWorldTools $direct Direct
& python -B "$PSScriptRoot\..\ReachabilityTests.py" --compare-launch "$test\Steam worlds" "$test\Direct worlds"
if($LASTEXITCODE){throw 'Steam and Direct seed matrices disagree'}
Set-GenesisLaunchMode $homeDir Steam
$back=& "$homeDir\current\Play.ps1" -Game $actual -PrepareOnly
Assert-Check ($back.SteamLaunch -and $back.StagedGame -eq $actual -and $back.Saves -eq $direct.Saves) 'Steam mode lost profile'
& $exe --release-profile $back.Runtime
if($LASTEXITCODE){throw 'Switch to Steam mode did not restore the Steam profile'}
Write-Output 'Steam to Direct to Steam kept the profile.'
$preset=Get-ChildItem "$homeDir\current\tools\world_presets" -File -Recurse|Select-Object -First 1
Assert-Check ($null -ne $preset) 'No world presets installed'
$bytes=[IO.File]::ReadAllBytes($preset.FullName)
Set-Content -LiteralPath $preset.FullName -Value 'damaged'
$failed=$false
try{& "$homeDir\current\Play.ps1" -Game $actual -PrepareOnly}catch{$failed=$_.Exception.Message -like '*Checksum*world_presets*'}
Assert-Check $failed 'Damaged preset was accepted'
[IO.File]::WriteAllBytes($preset.FullName,$bytes)
Set-Content "$homeDir\current\Ember.json" 'damaged'
$failed=$false
try{& "$homeDir\current\Play.ps1" -Game $actual -PrepareOnly}catch{$failed=$_.Exception.Message -like '*Checksum*'}
Assert-Check $failed 'Damaged installer content was accepted'
Install-GenesisApp $homeDir $actual $Archive
$again=& "$homeDir\current\Play.ps1" -Game $actual -PrepareOnly
Assert-Check ($again.SteamLaunch -and $again.Saves -eq $prepared.Saves) 'Profile changed during repair'
$failed=$false
try{Restore-PreviousGenesis $homeDir}catch{$failed=$_.Exception.Message -like '*Checksum*Ember.json*'}
Assert-Check $failed 'Rollback accepted a damaged build'
Assert-GenesisPackage "$homeDir\current"
Install-GenesisApp $homeDir $actual $Archive
Set-Content "$homeDir\previous\rollback-test.txt" 'older'
Restore-PreviousGenesis $homeDir
Assert-Check ((Get-Content "$homeDir\current\rollback-test.txt") -eq 'older') 'Rollback did not restore the previous build'
Assert-GenesisPackage "$homeDir\current"
Restore-PreviousGenesis $homeDir
Remove-GenesisApp "$homeDir\previous"
$moved=Join-Path $test 'Relocated'
[IO.Directory]::Move($homeDir,$moved)
$again=& "$moved\current\Play.ps1" -Game $actual -PrepareOnly
Assert-Check ($again.Saves -eq $prepared.Saves) 'Moved installation lost saves'
Remove-GenesisApp "$moved\current"
Assert-Check ((Get-Content $save) -eq 'preserve') 'Uninstall changed the profile'
Assert-GenesisGame $actual
Write-Output "Repair, rollback, relocation and uninstall preserved the mock profile. Test output: $test"
