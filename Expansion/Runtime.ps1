function Assert-GenesisRuntime([string]$SystemDir=[Environment]::SystemDirectory) {
    if(![Environment]::Is64BitProcess){throw 'Use 64-bit Windows PowerShell to run Genesis.'}
    # Match the MSVC toolset used by the packaged x64 binaries.
    $minimum=[version]'14.44.35207.0'
    foreach($name in 'msvcp140.dll','msvcp140_atomic_wait.dll','vcruntime140.dll','vcruntime140_1.dll'){
        $path=Join-Path $SystemDir $name
        $version=$null
        if(Test-Path -LiteralPath $path -PathType Leaf){
            $info=[Diagnostics.FileVersionInfo]::GetVersionInfo($path)
            $version=[version]::new($info.FileMajorPart,$info.FileMinorPart,$info.FileBuildPart,$info.FilePrivatePart)
        }
        if(!$version -or $version -lt $minimum){
            throw "Genesis needs Microsoft Visual C++ v14 (x64). $name is missing or outdated. Install or repair the x64 Redistributable from https://aka.ms/vc14/vc_redist.x64.exe and retry."
        }
    }
}

function Assert-GenesisGame([string]$Game) {
$expected = @{
 'oriwotw.exe'='7F6BF137F31C6E0FB644103A87A0CC66B9354CFD29C97D0EA2751407FF601D22'
 'UnityPlayer.dll'='2B3FB84A9AF767DD126EC484E61C1178F3AB5BA8952474C49467D5B0BE7B2C0C'
 'GameAssembly.dll'='475827A37396BDFBC6678B8C430F02BCFB6FCAE47162D570266911647A341A89'
 'oriwotw_Data\il2cpp_data\Metadata\global-metadata.dat'='C3704EEAAB71F0199CFDA92DD209799A168BF0F9229E8EB8BECD0446D52B35BE'
}
foreach ($key in $expected.Keys) {
 $path=Join-Path $Game $key
 if (!(Test-Path -LiteralPath $path -PathType Leaf) -or (Get-FileHash -LiteralPath $path).Hash -ne $expected[$key]) {
     throw "Missing or unsupported Ori file ($key). Verify Ori's installed files in Steam, then retry with the supported Steam build 5845748."
 }
}
}

# Windows PowerShell 5.1. All game paths are discovered at run time.
function Find-GenesisGame {
    param([string]$SteamRoot,[string]$Preferred,[switch]$Interactive)
    $locations=@()
    if($Preferred){$locations+=$Preferred}
    if(!$SteamRoot){
        $exe=(Get-ItemProperty 'HKCU:\Software\Valve\Steam' -ErrorAction SilentlyContinue).SteamExe
        if($exe){$SteamRoot=Split-Path $exe}
    }
    if($SteamRoot){
        $libs=@($SteamRoot)
        $vdf=Join-Path $SteamRoot 'steamapps\libraryfolders.vdf'
        if(Test-Path -LiteralPath $vdf){
            foreach($line in Get-Content -LiteralPath $vdf -Encoding utf8){
                if($line -match '^\s*"path"\s+"([^"]+)"'){$libs+=$Matches[1].Replace('\\','\')}
            }
        }
        foreach($lib in $libs){
            $manifest=Join-Path $lib 'steamapps\appmanifest_1057090.acf'
            if(!(Test-Path -LiteralPath $manifest)){continue}
            if((Get-Content -LiteralPath $manifest -Raw -Encoding utf8) -match '"installdir"\s+"([^"\\/]+)"'){
                $locations+=Join-Path $lib ('steamapps\common\'+$Matches[1])
            }
        }
    }
    foreach($location in $locations){
        if((Test-Path -LiteralPath "$location\oriwotw.exe" -PathType Leaf) -and
           (Test-Path -LiteralPath "$location\oriwotw_Data" -PathType Container)){return (Resolve-Path -LiteralPath $location).Path}
    }
    if($Interactive){
        Add-Type -AssemblyName System.Windows.Forms
        $picker=New-Object Windows.Forms.OpenFileDialog
        $picker.Title='Select Ori and the Will of the Wisps in your Steam library'
        $picker.Filter='Ori game|oriwotw.exe'
        try{if($picker.ShowDialog() -eq 'OK'){return Split-Path $picker.FileName}}finally{$picker.Dispose()}
    }
    throw 'Install Ori and the Will of the Wisps through Steam, then select its oriwotw.exe.'
}

function Assert-GenesisTools([string]$Root) {
    $revisions=@{
        'client.revision'='39be8facb50032c96da73d99b735328b0ebab444'
        'seedgen.revision'='d94ecfc999eb0e16ffcbafac071ca13f6f0ee6b8'
        'seedgen-c-interop.revision'='222ca9476a99a51867c1d01a8e6b184731b66ee6'
        'assets.revision'='9a337e70171c8bd03a6fc20e1f68aab8a686afb6'
    }
    foreach($file in $revisions.Keys){
        if(!(Test-Path -LiteralPath "$Root\$file") -or (Get-Content -Raw -LiteralPath "$Root\$file").Trim() -ne $revisions[$file]){
            throw "Incompatible $file. Repair Genesis to restore the matching tools."
        }
    }
    foreach($file in 'seedgen.exe','seedgen_interop.dll','areas.wotw','loc_data.csv','state_data.csv','credits','VERSION','assets','headers','world_presets','keyboard_bindings.json','controller_bindings.json'){
        if(!(Test-Path -LiteralPath "$Root\$file")){throw "Missing $file. Repair Genesis before starting the game."}
    }
}

function Assert-GenesisPackage([string]$Base) {
    $manifest=Get-Content -Raw -Encoding utf8 -LiteralPath "$Base\Genesis.package.json"|ConvertFrom-Json
    if(!$manifest.version -or !$manifest.files.'Play.ps1' -or !$manifest.files.'tools/seedgen.exe'){
        throw 'Incomplete Genesis package manifest. Run setup and choose Update or repair.'
    }
    foreach($part in $manifest.files.psobject.Properties){
        $path=Join-Path $Base $part.Name
        if(!(Test-Path -LiteralPath $path -PathType Leaf) -or (Get-FileHash -LiteralPath $path).Hash -ne $part.Value){
            throw "Checksum failed for $($part.Name). Run Genesis setup and choose Update or repair."
        }
    }
    Assert-GenesisTools "$Base\tools"
}

function Get-GenesisLaunchMode([string]$HomeDir){
    $path=Join-Path $HomeDir 'launch-mode.txt'
    if(!(Test-Path -LiteralPath $path)){return 'Steam'}
    $mode=([IO.File]::ReadAllText($path)).Trim()
    if($mode -notin 'Steam','Direct'){throw 'Choose a Genesis launch method in setup.'}
    return $mode
}
function Set-GenesisLaunchMode([string]$HomeDir,[ValidateSet('Steam','Direct')][string]$Mode){
    $path=Join-Path $HomeDir 'launch-mode.txt'
    $temp=$path+'.'+[guid]::NewGuid()
    [IO.File]::WriteAllText($temp,$Mode)
    if(Test-Path -LiteralPath $path){
        $backup=$temp+'.bak'
        [IO.File]::Replace($temp,$path,$backup)
        [IO.File]::Delete($backup)
    }else{[IO.File]::Move($temp,$path)}
}

function Get-GenesisTools([string]$Base) {
    $bundled=Join-Path $Base 'tools'
    if((Test-Path -LiteralPath "$Base\Genesis.package.json") -or (Test-Path -LiteralPath "$bundled\seedgen.exe")){return $bundled}
    # Source checkouts can reuse a developer's existing tools.
    return Join-Path $env:LOCALAPPDATA 'Programs\Ori and the Will of the Wisps Randomizer\randomizer'
}
