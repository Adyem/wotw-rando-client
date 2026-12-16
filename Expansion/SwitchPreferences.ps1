# Vary all client preferences on the second disposable world only.
function Get-SecondProfileSettings([string]$FirstWorld,[string]$SecondWorld){
    $first=Get-Content -Raw -LiteralPath "$FirstWorld\settings.json" | ConvertFrom-Json
    $second=Get-Content -Raw -LiteralPath "$SecondWorld\settings.json" | ConvertFrom-Json
    foreach($flag in $first.Flags.PSObject.Properties){
        $second.Flags.($flag.Name) = !$flag.Value
    }
    $second.Values.MapIconTransparency=0.35
    $second.Values.MapPanSpeed=1.25
    $count=0
    foreach($group in 'Flags','Values'){
        foreach($item in $first.$group.PSObject.Properties){
            if($second.$group.($item.Name) -eq $item.Value){throw "Identical test values for $($item.Name)"}
            $count++
        }
    }
    if($count -ne 22){throw "Expected 22 distinct client preferences, found $count"}
    return ($second | ConvertTo-Json -Depth 4)
}
