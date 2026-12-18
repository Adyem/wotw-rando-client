# Preserve unrelated Steam preferences byte for byte. Never overwrite another
# launch command or write the database while the Steam client owns it.
function Set-GenesisSteamOption {
    param([string]$Config,[string]$Entry,[switch]$Remove,[switch]$OfflineFixture)
    if(!$OfflineFixture -and (Get-Process steam -ErrorAction SilentlyContinue)){throw 'Exit Steam before changing the Ori launch option.'}
    if($Entry.Contains('"') -or $Entry.Contains('%')){throw 'The launcher path cannot contain quotes or percent signs.'}
    $exe=[IO.Path]::Combine([Environment]::SystemDirectory,'WindowsPowerShell\v1.0\powershell.exe')
    $command='"'+$exe+'" -NoProfile -File "'+$Entry+'" %command%'
    $quoted=$command.Replace('\','\\').Replace('"','\"')
    $encoding=[Text.UTF8Encoding]::new($false,$true)
    $raw=$encoding.GetString([IO.File]::ReadAllBytes($Config))
    $rows=[regex]::Matches($raw,'(?ms)^(?<ws>[ \t]+)"1057090"[ \t]*\r?\n\k<ws>\{(?<nl>\r?\n).*?^\k<ws>\}')
    if($rows.Count -ne 1){throw 'Steam has no unique entry for Ori. Play the original game once first.'}
    $row=$rows[0]
    $nl=$row.Groups['nl']
    $line=$row.Groups['ws'].Value+[char]9+'"LaunchOptions"'+[char]9+[char]9+'"'+$quoted+'"'+$nl.Value
    $existing=[regex]::Matches($row.Value,'(?im)^[ \t]*"LaunchOptions"[ \t]+"(?<value>.*)"[ \t]*\r?\n')
    if($existing.Count){
        if($existing.Count -ne 1 -or $existing[0].Groups['value'].Value -cne $quoted){
            if($Remove){return}
            throw 'Ori already has custom Steam launch options. They were left intact. Use direct play or clear the option in Steam first.'
        }
        if(!$Remove){return}
        $next=$raw.Remove($row.Index+$existing[0].Index,$existing[0].Length)
    }else{
        if($Remove){return}
        if($row.Value -match '"LaunchOptions"'){throw 'Unrecognized Steam option format.'}
        $next=$raw.Insert($nl.Index+$nl.Length,$line)
    }
    $temp=$Config+'.genesis-'+[guid]::NewGuid()
    [IO.File]::WriteAllText($temp,$next,$encoding)
    if((!$OfflineFixture -and (Get-Process steam -ErrorAction SilentlyContinue)) -or
       $encoding.GetString([IO.File]::ReadAllBytes($Config)) -cne $raw){throw 'Steam settings changed during setup. Try again.'}
    [IO.File]::Replace($temp,$Config,($temp+'.bak'))
}
