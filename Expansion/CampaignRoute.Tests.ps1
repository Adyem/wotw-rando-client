param([string]$OutputRoot="$PSScriptRoot\build")
$ErrorActionPreference='Stop'
$route=Join-Path $PSScriptRoot 'CampaignRoute.ps1'
$root=Join-Path $OutputRoot ("route-test-"+[guid]::NewGuid().ToString("N"))
$null=New-Item -ItemType Directory -Path $root
function Assert-RejectedRoute([string]$runtime,[bool]$world,[bool]$review=$false){
    try { $null=& $route -Runtime $runtime -FromWorld:$world -Review:$review }
    catch {return}
    throw 'Unexpected routing of invalid request'
}
if(& $route -Runtime $root){throw 'Exiting without a request should stop the launcher'}
foreach($slot in 0..9){
    $folder=Join-Path $root "Worlds\$slot"
    $null=New-Item -ItemType Directory -Path $folder
    [IO.File]::WriteAllText("$root\next-world.txt",[string]$slot)
    Assert-RejectedRoute $root $false
    [IO.File]::WriteAllText("$folder\campaign.json",(@{slot=$slot}|ConvertTo-Json))
    Assert-RejectedRoute $root $false
    [IO.File]::WriteAllText("$folder\world.wotwr","test")
    $next=& $route -Runtime $root
    if($next.World -cne [string]$slot -or $null -ne $next.ReturnSlot){throw 'Wrong randomized slot'}
    $other=[string](9-$slot)
    [IO.File]::WriteAllText("$folder\next-world.txt","return:$other")
    $back=& $route -Runtime $folder -FromWorld
    if($back.ReturnSlot -cne $other -or $null -ne $back.World){throw 'Wrong return slot'}
    Assert-RejectedRoute $folder $true $true
    Assert-RejectedRoute $folder $false
    foreach($options in '000','011','101','110','211','2111010010011','21110100100110','21110100100111','21110100100111010400','21110100100110400050','2111100000000110010400200100'){
        [IO.File]::WriteAllText("$folder\next-world.txt","standard:${other}:$options")
        $standard=& $route -Runtime $folder -FromWorld
        if($standard.ReturnSlot -cne $other -or $standard.Options -cne $options -or $standard.World){throw 'Wrong standard campaign settings'}
        Assert-RejectedRoute $folder $true $true
    }
    [IO.File]::WriteAllText("$folder\campaign.json",(@{slot=[int]$other}|ConvertTo-Json))
    Assert-RejectedRoute $root $false
}
foreach($bad in '','-1','01','10','return:00','return:/','return:10','standard:0:300','standard:3:012','standard:10:111','standard:1:0',"return:0`n","1`n"){
    [IO.File]::WriteAllText("$root\next-world.txt",$bad)
    Assert-RejectedRoute $root $true
    Assert-RejectedRoute $root $false
}
Write-Output 'All 10 slot transfers and invalid request checks passed.'
