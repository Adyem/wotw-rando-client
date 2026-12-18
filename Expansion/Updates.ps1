# Only the stable entry on the Genesis fork's main branch advertises a release.
# Never accept a command, download host or local path from the manifest.
function Get-GenesisUpdate([string]$Json,[version]$Installed){
    if(!$Json -or $Json.Length -gt 8192){return}
    try{$index=ConvertFrom-Json -InputObject $Json -ErrorAction Stop}catch{return}
    if($index -is [array] -or $index.schema -ne 1 -or !$index.stable){return}
    $item=$index.stable
    if($item -is [array] -or $item.version -isnot [string] -or $item.sha256 -isnot [string]){return}
    if($item.version -cnotmatch '\A(0|[1-9][0-9]{0,4})(\.(0|[1-9][0-9]{0,4})){3}\z' -or
       $item.sha256 -notmatch '\A[0-9a-f]{64}\z'){return}
    if([version]$item.version -le $Installed){return}
    $v=$item.version
    $name="Genesis-$v-Setup.exe"
    return [PSCustomObject]@{Version=$v;Name=$name;Hash=$item.sha256;
        Uri="https://github.com/Adyem/wotw-rando-client/releases/download/genesis-v$v/$name"}
}

function Test-GenesisDownload([byte[]]$Bytes,[string]$Expected){
    if(!$Bytes -or $Bytes.Length -lt 2 -or $Bytes[0] -ne 77 -or $Bytes[1] -ne 90){return $false}
    $sha=[Security.Cryptography.SHA256]::Create()
    try{return [BitConverter]::ToString($sha.ComputeHash($Bytes)).Replace('-','') -eq $Expected}
    finally{$sha.Dispose()}
}

function Invoke-GenesisUpdateCheck([version]$Installed){
    $client=$null
    $offer=$null
    try{
        Add-Type -AssemblyName System.Net.Http
        [Net.ServicePointManager]::SecurityProtocol=[Net.SecurityProtocolType]::Tls12
        $client=[Net.Http.HttpClient]::new()
        $client.Timeout=[TimeSpan]::FromSeconds(3)
        $client.MaxResponseContentBufferSize=8192
        $source='https://raw.githubusercontent.com/Adyem/wotw-rando-client/main/Expansion/installer/update.json'
        $json=$client.GetStringAsync($source).GetAwaiter().GetResult()
        $offer=Get-GenesisUpdate $json $Installed
        if(!$offer){return $false}
        Add-Type -AssemblyName System.Windows.Forms
        $answer=[Windows.Forms.MessageBox]::Show("Genesis $($offer.Version) is available. You have $Installed. Download and open Setup now? Choose No to keep playing this version.",'Genesis update','YesNo','Question')
        if($answer -ne 'Yes'){return $false}
        $client.Dispose()
        $client=[Net.Http.HttpClient]::new()
        $client.Timeout=[TimeSpan]::FromSeconds(120)
        $client.MaxResponseContentBufferSize=64MB
        $data=$client.GetByteArrayAsync($offer.Uri).GetAwaiter().GetResult()
        if(!(Test-GenesisDownload $data $offer.Hash)){throw 'Installer verification failed.'}
        $dir=Join-Path $env:LOCALAPPDATA ('Genesis\Updates\'+[guid]::NewGuid())
        $null=New-Item -ItemType Directory -Path $dir -Force
        $exe=Join-Path $dir $offer.Name
        [IO.File]::WriteAllBytes($exe,$data)
        if((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -ne $offer.Hash){throw 'Installer file changed.'}
        Start-Process -FilePath $exe -WorkingDirectory $dir -ErrorAction Stop
        return $true
    }catch{
        if($offer){Write-Warning "Update unavailable. $($_.Exception.Message) Continuing with Genesis $Installed."}
        return $false
    }finally{if($client){$client.Dispose()}}
}
