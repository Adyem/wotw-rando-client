param([Parameter(Mandatory)][string]$Runtime,[switch]$FromWorld,[switch]$Review)
$ErrorActionPreference='Stop'
$request=Join-Path $Runtime 'next-world.txt'
if(!(Test-Path -LiteralPath $request -PathType Leaf)){return}
$next=Get-Content -Raw -LiteralPath $request
if($FromWorld){
    $bonus='(?:0[1-9]0|[1-3][0-9]0|400)'
    if(!$Review -and $next -cmatch "\Astandard:([0-9]):([0-2][01]{2}(?:[01]{10}|[01]{11}(?:$bonus{2})?|[01]{13}$bonus{4})?)\z"){
        return [pscustomobject]@{ World=$null; ReturnSlot=$Matches[1]; Options=$Matches[2] }
    }
    if($Review -or !$next -or $next -cnotmatch '\Areturn:([0-9])\z'){throw 'Invalid return slot'}
    return [pscustomobject]@{ World=$null; ReturnSlot=$next.Substring(7) }
}
if(!$next -or $next -cnotmatch '\A[0-9]\z'){throw 'Invalid campaign request'}
$folder=Join-Path $Runtime "Worlds\$next"
$metadata=Get-Content -Raw -LiteralPath "$folder\campaign.json" | ConvertFrom-Json
if($null -eq $metadata.slot -or [string]$metadata.slot -cne $next){throw 'Campaign slot mismatch'}
if(!(Test-Path -LiteralPath "$folder\world.wotwr" -PathType Leaf)){throw 'Missing generated world'}
return [pscustomobject]@{ World=$next; ReturnSlot=$null }
