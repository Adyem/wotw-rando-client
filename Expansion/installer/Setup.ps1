param([switch]$Remove)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Windows.Forms
. "$PSScriptRoot\Deployment.ps1"
function Select-GenesisMethod([string]$Current){
    $form=New-Object Windows.Forms.Form
    $form.Text="How should Genesis start?   (Current choice: $Current)"
    $form.StartPosition='CenterScreen'
    $form.FormBorderStyle='FixedDialog'
    $form.MaximizeBox=$false
    $form.ClientSize=New-Object Drawing.Size(490,168)
    foreach($row in 0,1){
        $button=New-Object Windows.Forms.Button
        $button.SetBounds(14,(12+76*$row),462,68)
        $button.Text=@("Steam + community injector`r`nUses the installed game and asks for administrator permission.",
                       "Direct launch`r`nUses a separate game copy and needs no administrator prompt.")[$row]
        $button.DialogResult=@('Yes','No')[$row]
        $form.Controls.Add($button)
    }
    try{$result=$form.ShowDialog()}finally{$form.Dispose()}
    if($result -eq 'Yes'){return 'Steam'}
    if($result -eq 'No'){return 'Direct'}
}
function Show-SetupMessage([string]$Text,[string]$Buttons='OK'){
    return [Windows.Forms.MessageBox]::Show($Text,'Genesis 0.1.0 - Setup',$Buttons,'Information')
}
try {
    if(Get-Process oriwotw -ErrorAction SilentlyContinue){throw 'Close Ori before running setup.'}
    $install=Join-Path $env:LOCALAPPDATA 'Programs\Genesis'
    $cache=Join-Path $env:LOCALAPPDATA 'Genesis'
    $shortcut=Join-Path ([Environment]::GetFolderPath('Programs')) 'Genesis - Ori.lnk'
    $steamMarker=Join-Path $install 'steam-profile.txt'
    $entry=Join-Path $install 'current\SteamEntry.ps1'
    if(!$Remove -and (Test-Path -LiteralPath "$install\current\Genesis.package.json")){
        $options=New-Object Windows.Forms.Form
        $options.Text='Manage Genesis'
        $options.StartPosition='CenterScreen'
        $options.FormBorderStyle='FixedDialog'
        $options.MaximizeBox=$false
        $options.MinimizeBox=$false
        $options.ClientSize=New-Object Drawing.Size(340,224)
        $i=0
        foreach($caption in 'Update or repair','Restore previous version','Change launch method','Uninstall'){
            $button=New-Object Windows.Forms.Button
            $button.Text=$caption
            $button.SetBounds(18,(15+50*$i),304,42)
            $button.DialogResult=@('Yes','Retry','OK','No')[$i]
            if($i -eq 1){$button.Enabled=Test-Path -LiteralPath "$install\previous\Genesis.package.json"}
            $options.Controls.Add($button)
            $i++
        }
        try{$choice=$options.ShowDialog()}finally{$options.Dispose()}
        if($choice -eq 'OK'){
            $mode=Select-GenesisMethod (Get-GenesisLaunchMode $install)
            if($mode){Set-GenesisLaunchMode $install $mode}
            return
        }
        if($choice -eq 'Retry'){Restore-PreviousGenesis $install;[void](Show-SetupMessage 'Previous version restored.');return}
        if($choice -eq 'No'){$Remove=$true}elseif($choice -ne 'Yes'){return}
    }
    if($Remove){
        if((Show-SetupMessage 'Remove Genesis? Your worlds, settings and templates will be kept.' YesNo) -ne 'Yes'){return}
        if(Test-Path -LiteralPath $steamMarker){
            $config=(Get-Content -Raw -LiteralPath $steamMarker).Trim()
            if(Test-Path -LiteralPath $config){Set-GenesisSteamOption $config $entry -Remove}
            Remove-Item -LiteralPath $steamMarker
        }
        foreach($part in 'previous','current'){
            if(Test-Path -LiteralPath "$install\$part"){Remove-GenesisApp "$install\$part"}
        }
        if(Test-Path -LiteralPath $shortcut){Remove-Item -LiteralPath $shortcut}
        if(Test-Path -LiteralPath "$install\launch-mode.txt"){Remove-Item -LiteralPath "$install\launch-mode.txt"}
        [void](Show-SetupMessage 'Genesis removed. Your profile remains in LocalAppData\Genesis\Profiles.')
        return
    }
    Assert-GenesisRuntime
    if(!(Test-Path -LiteralPath "$env:SystemRoot\System32\tar.exe" -PathType Leaf)){throw 'Windows tar.exe is missing. Update or repair Windows before installing Genesis.'}
    $game=Find-GenesisGame -Interactive
    Assert-GenesisGame $game
    $mode=Get-GenesisLaunchMode $install
    if(!(Test-Path -LiteralPath "$install\launch-mode.txt")){$mode=Select-GenesisMethod $mode}
    if(!$mode){return}
    if((Show-SetupMessage "Install or repair Genesis for this Windows user? Setup retrieves the verified Ori community release 4.45.2 from GitHub (166 MB) if needed. No original game files will be replaced." YesNo) -ne 'Yes'){return}
    $null=New-Item -ItemType Directory -Force -Path $cache
    $form=New-Object Windows.Forms.Form
    $form.Text='Genesis'
    $form.Width=520;$form.Height=130;$form.ControlBox=$false;$form.StartPosition='CenterScreen'
    $label=New-Object Windows.Forms.Label
    $label.Dock='Fill';$label.TextAlign='MiddleCenter'
    $label.Text='Checking game files and preparing Genesis. This can take several minutes.'
    $form.Controls.Add($label);$form.Show();$form.Refresh()
    try{Install-GenesisApp $install $game "$cache\WotwRando-4.45.2.tar.gz"}finally{$form.Close();$form.Dispose()}
    Set-GenesisLaunchMode $install $mode
    $launch='Launch.cmd'
    # Remove only the obsolete option our previous installer recorded.
    if(Test-Path -LiteralPath $steamMarker){
        $config=(Get-Content -Raw -LiteralPath $steamMarker).Trim()
        if(Test-Path -LiteralPath $config){Set-GenesisSteamOption $config $entry -Remove}
        Remove-Item -LiteralPath $steamMarker
    }
    $shell=New-Object -ComObject WScript.Shell
    $link=$shell.CreateShortcut($shortcut)
    $link.TargetPath="$install\current\$launch";$link.WorkingDirectory="$install\current"
    $link.IconLocation="$game\oriwotw.exe,0";$link.Save()
    if((Show-SetupMessage 'Genesis is installed. Start it now? You can also use Genesis - Ori in the Start menu.' YesNo) -eq 'Yes'){
        Start-Process -FilePath $shortcut
    }
}catch{[void](Show-SetupMessage $_.Exception.Message);exit 1}
