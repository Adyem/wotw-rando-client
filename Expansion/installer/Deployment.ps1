$ErrorActionPreference='Stop'
. "$PSScriptRoot\app\Runtime.ps1"
. "$PSScriptRoot\SteamOption.ps1"
$archiveHash='79698d2501cf85e6fa8c35607ef2d07adb74ca9b704954383cc72833e13f542d'
$releaseUrl='https://github.com/ori-community/rando-build/releases/download/4.45.2/WotwRando.tar.gz'

function Assert-InstallFolder([string]$Target){
    if(!(Test-Path -LiteralPath $Target)){return}
    $dir=Get-Item -LiteralPath $Target -Force
    if(!$dir.PSIsContainer -or $dir.LinkType){throw 'Select a local folder for Genesis.'}
    if(!(Test-Path -LiteralPath "$Target\Genesis.package.json" -PathType Leaf)){
        throw 'This folder does not contain a Genesis installation.'
    }
}

function Remove-GenesisApp([string]$Target){
    Assert-InstallFolder $Target
    $base=(Resolve-Path -LiteralPath $Target).Path
    if((Split-Path -Leaf $base) -notin 'current','previous'){throw 'Unexpected application directory.'}
    # The only expected link is the read-only path to Ori data. Unlink it
    # non-recursively before checking the rest of the managed directory.
    $link=Join-Path $base 'play\oriwotw_Data'
    if(Test-Path -LiteralPath "$base\play"){
        if((Get-Item -LiteralPath "$base\play").LinkType){throw 'Unexpected play directory link.'}
        $item=Get-Item -LiteralPath $link -Force -ErrorAction SilentlyContinue
        if($item -and $item.LinkType -eq 'Junction'){[IO.Directory]::Delete($link,$false)}
        elseif($item){throw 'Unexpected local game data directory.'}
    }
    $todo=New-Object 'System.Collections.Generic.Stack[string]'
    $todo.Push($base)
    while($todo.Count){
        foreach($item in Get-ChildItem -LiteralPath $todo.Pop() -Force){
            if($item.Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Unexpected link in the installation.'}
            if($item.PSIsContainer){$todo.Push($item.FullName)}
        }
    }
    Remove-Item -LiteralPath $base -Recurse -Force
}

function Install-GenesisApp([string]$HomeDir,[string]$Game,[string]$Archive){
    Assert-GenesisGame $Game
    foreach($part in 'current','previous'){Assert-InstallFolder "$HomeDir\$part"}
    if(!(Test-Path -LiteralPath $Archive)){
        $temp=$Archive+'.'+[guid]::NewGuid()
        [Net.ServicePointManager]::SecurityProtocol=[Net.SecurityProtocolType]::Tls12
        $client=New-Object Net.WebClient
        try{$client.DownloadFile($releaseUrl,$temp)}finally{$client.Dispose()}
        if((Get-FileHash -LiteralPath $temp).Hash -ne $archiveHash){throw 'Download verification failed. Please retry setup.'}
        [IO.File]::Move($temp,$Archive)
    }
    if((Get-FileHash -LiteralPath $Archive).Hash -ne $archiveHash){throw 'Incorrect community release archive. Use the official 4.45.2 archive.'}
    $null=New-Item -ItemType Directory -Force -Path $HomeDir
    if((Get-Item -LiteralPath $HomeDir).LinkType){throw 'Installation root cannot be a directory link.'}
    $stage=Join-Path $HomeDir ('pending-'+[guid]::NewGuid())
    Copy-Item -LiteralPath "$PSScriptRoot\app" -Destination $stage -Recurse
    $tools=Join-Path $stage 'tools'
    $parts=@('Injector.exe','InjectLoader.dll','seedgen.exe','seedgen_interop.dll','headers','areas.wotw','loc_data.csv','state_data.csv','world_presets',
             'client.revision','seedgen.revision','seedgen-c-interop.revision','assets.revision','credits','VERSION',
             'assets/icons','assets/map_icons','assets/textures','assets/sounds')|ForEach-Object{"randomizer/$_"}
    & "$env:SystemRoot\System32\tar.exe" -xzf $Archive -C $tools --strip-components 1 @parts
    if($LASTEXITCODE){throw 'Could not extract the verified community tools.'}
    Assert-GenesisTools $tools
    $manifest=Get-Content -Raw -LiteralPath "$stage\Genesis.package.json"|ConvertFrom-Json
    foreach($file in $manifest.files.psobject.Properties){
        if((Get-FileHash -LiteralPath (Join-Path $stage $file.Name)).Hash -ne $file.Value){throw "Installer file damaged: $($file.Name)"}
    }
    foreach($file in Get-ChildItem -LiteralPath $tools -Recurse -File){
        $name=$file.FullName.Substring($stage.Length+1).Replace('\','/')
        if(!$manifest.files.psobject.Properties[$name]){
            $manifest.files|Add-Member -NotePropertyName $name -NotePropertyValue (Get-FileHash -LiteralPath $file.FullName).Hash
        }
    }
    $manifest|ConvertTo-Json -Depth 4|Set-Content -Encoding utf8 -LiteralPath "$stage\Genesis.package.json"
    Assert-GenesisPackage $stage
    Set-Content -Encoding utf8 -LiteralPath "$stage\game.txt" -Value $Game
    if(Test-Path -LiteralPath "$HomeDir\previous"){Remove-GenesisApp "$HomeDir\previous"}
    if(Test-Path -LiteralPath "$HomeDir\current"){[IO.Directory]::Move("$HomeDir\current","$HomeDir\previous")}
    try{[IO.Directory]::Move($stage,"$HomeDir\current")}
    catch{
        if(Test-Path -LiteralPath "$HomeDir\previous"){[IO.Directory]::Move("$HomeDir\previous","$HomeDir\current")}
        throw
    }
}
function Restore-PreviousGenesis([string]$HomeDir){
    foreach($part in 'previous','current'){
        if(!(Test-Path -LiteralPath "$HomeDir\$part")){throw 'No earlier installation available.'}
        Assert-InstallFolder "$HomeDir\$part"
    }
    Assert-GenesisPackage "$HomeDir\previous"
    $temp=Join-Path $HomeDir ('swap-'+[guid]::NewGuid())
    [IO.Directory]::Move("$HomeDir\current",$temp)
    try{[IO.Directory]::Move("$HomeDir\previous","$HomeDir\current")}
    catch{[IO.Directory]::Move($temp,"$HomeDir\current");throw}
    [IO.Directory]::Move($temp,"$HomeDir\previous")
}
