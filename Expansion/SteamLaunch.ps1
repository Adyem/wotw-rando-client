# Release-only launcher. Steam owns Ori. The community helper owns its normal
# Windows permission prompt. Never change Steam options or the retail folder.
function Initialize-GenesisSteamSession([string]$Runtime,[string]$Tools){
    foreach($name in 'Injector.exe','InjectLoader.dll','seedgen.exe','seedgen.revision'){
        $source=Join-Path $Tools $name
        $target=Join-Path $Runtime $name
        if(!(Test-Path -LiteralPath $source -PathType Leaf)){throw "Missing $name. Repair Genesis."}
        if((Test-Path -LiteralPath $target) -and (Get-Item -LiteralPath $target).LinkType){throw 'Unexpected link in session.'}
        Copy-Item -LiteralPath $source -Destination $target -Force
    }
    Set-Content -LiteralPath "$Runtime\genesis.release" -Encoding ASCII -Value 'Genesis-Steam-1'
}

function Start-GenesisSteamGame([string]$Game,[string]$Runtime,[string]$Tools){
    $steam=(Get-ItemProperty 'HKCU:\Software\Valve\Steam' -ErrorAction SilentlyContinue).SteamExe
    if(!$steam -or !(Test-Path -LiteralPath $steam -PathType Leaf)){throw 'Start Steam and sign in before opening Genesis.'}
    if(Get-Process oriwotw,Injector -ErrorAction SilentlyContinue){throw 'Close Ori and the community randomizer before starting Genesis.'}
    Write-Host 'Starting Ori through Steam. Wait for Genesis to appear before selecting a save.'
    Start-Process -FilePath $steam -ArgumentList '-applaunch 1057090'
    $deadline=[DateTime]::UtcNow.AddSeconds(120)
    do{
        Start-Sleep -Milliseconds 250
        $games=@(Get-Process oriwotw -ErrorAction SilentlyContinue)
        if($games.Count -gt 1){throw 'More than one Ori session detected. Close all copies and try again.'}
        if($games.Count -eq 1){
            $ori=$games[0]
            if($ori.Path -ne "$Game\oriwotw.exe"){throw 'Steam started a different Ori installation. Run Genesis setup again.'}
            if($ori.MainWindowTitle -eq 'OriAndTheWilloftheWisps'){break}
        }
        if([DateTime]::UtcNow -gt $deadline){throw 'Ori was not ready. Check Steam and close Ori before retrying Genesis.'}
    }while($true)
    foreach($name in 'Injector.exe','InjectLoader.dll'){
        if((Get-FileHash -LiteralPath "$Runtime\$name").Hash -ne (Get-FileHash -LiteralPath "$Tools\$name").Hash){
            throw 'Community launcher files changed. Close Ori and repair Genesis.'
        }
    }
    if($ori.HasExited -or (Get-Process Injector -ErrorAction SilentlyContinue)){throw 'Launch interrupted. Close Ori and try again.'}
    Write-Host 'The Ori community injector will request administrator permission.'
    try {
        Start-Process -FilePath "$Runtime\Injector.exe" -WorkingDirectory $Runtime -Verb Open -ErrorAction Stop
    } catch {
        throw 'Genesis did not start. If you declined the Windows prompt, close Ori without selecting a save.'
    }
    $deadline=[DateTime]::UtcNow.AddSeconds(60)
    do{
        if($ori.HasExited){throw 'Ori exited before Genesis was ready.'}
        if((Test-Path -LiteralPath "$Runtime\Expansion.log") -and
           (Select-String -Quiet -LiteralPath "$Runtime\Expansion.log" -SimpleMatch 'Genesis 0.1.10 GameReady')){
            Write-Host 'Genesis is ready.'
            return $ori
        }
        Start-Sleep -Milliseconds 250
    }while([DateTime]::UtcNow -lt $deadline)
    throw 'Genesis did not confirm startup. Close Ori and the community injector without opening a save.'
}
