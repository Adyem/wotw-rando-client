param([switch]$LaunchGenesis, [string]$Executable)
$ErrorActionPreference='Stop'
# Steam starts a new process and does not inherit Launch.cmd's environment.
# The request exists only while this launcher is waiting in this Windows session.
$name='Local\Genesis.Ori.1057090.Launch'
if($LaunchGenesis){
    if(Get-Process oriwotw -ErrorAction SilentlyContinue){throw 'Close Ori first.'}
    $steam=(Get-ItemProperty 'HKCU:\Software\Valve\Steam').SteamExe
    if(!(Test-Path -LiteralPath $steam -PathType Leaf)){throw 'Steam was not found.'}
    $created=$false
    $request=[Threading.EventWaitHandle]::new($false,[Threading.EventResetMode]::AutoReset,$name,[ref]$created)
    try {
        if(!$created){throw 'A Genesis launch is already pending.'}
        Write-Host 'Waiting for Steam to start Genesis...'
        Start-Process -FilePath $steam -ArgumentList '-applaunch 1057090'
        if(!$request.WaitOne(90000)){
            throw "Steam did not start Genesis. Check Ori's Launch Options in Steam. See Expansion\README.md."
        }
    } finally { $request.Dispose() }
    return
}

# Steam substitutes the original command for %command% in Ori's launch options.
if(!$Executable -or (Split-Path -Leaf $Executable) -ine 'oriwotw.exe' -or
   !(Test-Path -LiteralPath $Executable -PathType Leaf)){throw 'Expected the Ori executable from Steam.'}
$game=Split-Path -Parent $Executable
try { $request=[Threading.EventWaitHandle]::OpenExisting($name) }
catch [Threading.WaitHandleCannotBeOpenedException] { $request=$null }
if(!$request){
    Push-Location -LiteralPath $game
    try { & $Executable @args | Out-Null } finally { Pop-Location }
    return
}
try { [void]$request.Set() } finally { $request.Dispose() }
# Steam can inherit a different PowerShell edition's module search path.
$env:PSModulePath="$PSHOME\Modules;$env:PSModulePath"
Import-Module "$PSHOME\Modules\Microsoft.PowerShell.Utility\Microsoft.PowerShell.Utility.psd1"
try {
    & "$PSScriptRoot\Play.ps1" -Game $game -CampaignLauncher
} catch {
    $_ | Out-String | Set-Content -LiteralPath "$PSScriptRoot\build\steam-launch-error.log"
    throw
}
