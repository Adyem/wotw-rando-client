param([Parameter(Mandatory=$true)][string]$Run)
$ErrorActionPreference='Stop'
$events=@(Import-Csv "$Run\timeline.csv")
$offset='1.8'
if((Test-Path "$Run\review.mp4") -and $events[-1].event -eq 'complete'){
    $duration=& ffprobe -v quiet -show_entries format=duration -of default=nw=1:nk=1 "$Run\review.mp4"
    if($duration){
        $lead=[double]$duration-[double]$events[-1].seconds-0.1
        if($lead -ge 0 -and $lead -lt 4){$offset=$lead.ToString('0.00',[cultureinfo]::InvariantCulture)}
    }
}
$rows=foreach($first in $events | Where-Object event -eq 'start'){
    $end=$events | Where-Object { $_.take -eq $first.take -and $_.event -eq 'end' } | Select-Object -First 1
    $state='missing'
    if($end){
        $ok=switch($first.context){
            ground {([int]$end.ground -eq [int]$first.expected -and [int]$end.air -eq 0)}
            air {([int]$end.air -eq [int]$first.expected -and [int]$end.ground -eq 0)}
            regen {
                $signals=@($events | Where-Object { $_.take -eq $first.take } | ForEach-Object event)
                ($end.cast -eq '1' -and 'heal-complete' -in $signals -and ($first.mode -eq 'Original' -or 'release-effect' -in $signals))
            }
            enemy {([int]$end.hits -gt 0 -and ($first.mode -eq 'Original' -or $end.marks -eq '1') -and ($first.mode -ne 'radiant' -or $end.ready -eq '1'))}
        }
        $state=if($ok){'observed'}else{'retry'}
    }
    [pscustomobject]@{take=1+[int]$first.take;start=$first.seconds;end=$end.seconds;mode=$first.mode;context=$first.context;requested=$first.expected;ground=$end.ground;air=$end.air;hits=$end.hits;mark=$end.marks;sealReady=$end.ready;cast=$end.cast;status=$state}
}
$rows | Export-Csv "$Run\takes.csv" -NoTypeInformation -Encoding UTF8
$rows | Group-Object status | Select-Object Name,Count
$body=($rows | ConvertTo-Html -Fragment) -join [Environment]::NewLine
@"
<!doctype html><meta charset="utf-8"><title>Genesis | Move review</title>
<style>body{background:#071922;color:#dcf7ff;font:15px system-ui;margin:2vw}video{width:100%;max-height:53vh;background:black}table{width:100%;border-collapse:collapse}th,td{padding:7px;text-align:left;border-bottom:1px solid #26404e}tr:hover,tr.selected{background:#155463}tr{cursor:pointer}th{color:#86e6f4}.retry{color:#ffd39b}header{position:sticky;top:0;background:#071922;padding-bottom:12px}input{width:5em}</style>
<header><div style="display:flex"><video style="min-width:0" controls src="review.mp4"></video><video style="min-width:0" id="ref" muted hidden src="review.mp4"></video></div><p>Select a take to loop it. The original plays on the right for comparison. The on-screen clock starts about <input id="offset" value="$offset" type=number step=".05"> s into the recording. <button id="slow">Half speed</button> <button id="clear">Play all</button></p></header>
<h2>Genesis / Move review</h2><p>Observed means the game reported the action. Inspect the video for color, timing, silhouette and visual consistency.</p>
$body
<script>
const v=document.querySelector('video'), rows=[...document.querySelectorAll('tr')].slice(1);
const ref=document.getElementById('ref'), offset=document.getElementById('offset');
let a=0,b=Infinity,delta=0,limit=0;
function sync(){
 if(ref.hidden)return;
 const t=Math.min(limit,v.currentTime+delta);
 if(Math.abs(ref.currentTime-t)>.09)ref.currentTime=t;
 ref.playbackRate=v.playbackRate;
 if(v.paused||t>=limit)ref.pause();else if(ref.paused)ref.play().catch(()=>{});
}
for(const event of ['play','pause','ratechange','seeked'])v.addEventListener(event,sync);
for(const r of rows){
 if(r.lastElementChild.textContent!='observed')r.className='retry';
 r.onclick=()=>{rows.forEach(x=>x.classList.remove('selected'));r.classList.add('selected');
 a=+r.cells[1].textContent + +offset.value;b=+r.cells[2].textContent + +offset.value;
 const base=rows.find(x=>x.cells[3].textContent==='Original'&&[4,5].every(i=>x.cells[i].textContent===r.cells[i].textContent));
 ref.pause();ref.hidden=!base||base===r;
 if(!ref.hidden){delta=+base.cells[1].textContent-r.cells[1].textContent;limit=+base.cells[2].textContent + +offset.value;}
 if(b<=a)b=Infinity;v.currentTime=a;v.play().catch(()=>{})}
}
v.ontimeupdate=()=>{if(v.currentTime>=b)v.currentTime=a;sync()};
offset.onchange=()=>document.querySelector('tr.selected')?.click();
document.getElementById('slow').onclick=()=>{v.playbackRate=v.playbackRate===1 ? .5 : 1;sync()};
document.getElementById('clear').onclick=()=>{ref.pause();ref.hidden=true;b=Infinity;v.play()};
</script>
"@ | Set-Content "$Run\review.html" -Encoding UTF8
