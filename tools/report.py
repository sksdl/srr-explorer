import html
import json
from pathlib import Path

CSS = """
:root{--accent:#175847;--ink:#172d27;--muted:#58665f;--line:#cbd6d1;--soft:#f0f5f2}
*{box-sizing:border-box}body{margin:0;background:#fff;color:var(--ink);font:16px/1.55 -apple-system,BlinkMacSystemFont,'Segoe UI',sans-serif}
main{max-width:1240px;margin:auto;padding:20px 28px}header{border-top:5px solid var(--accent);border-bottom:1px solid var(--line);padding:12px 0}
h1{font-size:30px;letter-spacing:-.6px;margin:0}h2{font-size:20px;margin:24px 0 10px}p{margin:8px 0}.eyebrow{color:var(--accent);font:600 13px/1.4 ui-monospace,monospace;text-transform:uppercase;letter-spacing:1px}
.muted{color:var(--muted);font-size:14px}.controls{display:flex;align-items:center;gap:12px;flex-wrap:wrap;padding:10px 0}
button,select,input{font:inherit;min-height:44px;border:1px solid var(--line);background:#fff;color:var(--ink);padding:7px 12px;border-radius:3px}input[type=range]{accent-color:var(--accent)}
button{cursor:pointer}button:hover{background:var(--soft)}:focus-visible{outline:3px solid var(--accent);outline-offset:3px}
.verdict{background:var(--soft);border-left:4px solid var(--accent);padding:12px 18px}.verdict strong{font-size:21px;display:block}
.scroll{overflow:auto}.mobilehint{display:none}table{width:100%;border-collapse:collapse;font-size:14px}th,td{text-align:left;padding:8px 10px;border:1px solid var(--line);vertical-align:top}th{background:var(--soft);font-weight:600}
code{font:13px/1.5 ui-monospace,monospace;overflow-wrap:anywhere}.timeline{min-width:650px}.timeline td{white-space:nowrap}.selected{box-shadow:inset 4px 0 var(--accent);background:#f0f5f2}.debt{margin-top:14px}.empty{padding:14px;border:1px solid var(--line)}
details{margin:20px 0}summary{cursor:pointer;min-height:44px;padding-top:8px}footer{margin-top:28px;border-top:1px solid var(--line);padding:12px 0;color:var(--muted);font-size:13px}
.inspection{display:grid;grid-template-columns:1.05fr 1fr;gap:20px;margin-top:12px}.inspection section{min-width:0}.inspection h2{margin:0 0 10px}.inspection .debt{margin:0}.source{border:1px solid var(--line);background:var(--soft);padding:10px;overflow:auto}.source pre{margin:8px 0 0;font:14px/1.45 ui-monospace,Menlo,monospace;white-space:pre-wrap;overflow-wrap:anywhere}code.loc{overflow-wrap:normal}.source code.loc{white-space:nowrap}.source mark{background:#dcece3;color:var(--ink);display:inline-block;width:100%}.debt code{white-space:normal}.event-note{font-size:14px;color:var(--muted)}
@media(max-width:800px){.inspection{grid-template-columns:1fr}}
@media(max-width:640px){main{padding:16px}h1{font-size:26px}.controls>*{max-width:100%}table{font-size:13px}th,td{padding:7px}.verdict strong{font-size:19px}.mobilehint{display:block}}
@media print{main{padding:0}.controls,button{display:none}table{font-size:10px}h1{font-size:24px}.scroll{overflow:visible}}
"""

def write_report(result, path):
    # Embed measured traces only. Browsers inspect/replay recorded choices; C exploration runs in the CLI.
    data = json.dumps(result, ensure_ascii=False).replace("<", "\\u003c")
    page = """<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>SRR Explorer | QNX 8.0 IPC trace</title><style>CSS</style><main>
<header><div class="eyebrow">QNX 8.0 / Host IPC inspection</div><h1>SRR Explorer</h1><p>Find the receive that still owes a reply.</p><p class="muted">Each case is a recorded run of a QNX message server test. The reply ledger lists every received message and whether it was answered.</p><div class="muted">Compiled C · bounded IPC choices · saved execution replay</div></header>
<div class="controls"><label for="case">Recorded outcome</label><select id="case"></select><button id="download">Save this schedule</button></div>
<div class="verdict" aria-live="polite"><strong id="verdict"></strong><span id="reason"></span></div>
<p class="muted" id="coverage"></p>
<div class="controls"><button id="prev">Previous event</button><label for="cursor">Event</label><input id="cursor" type="range" min="0" value="0"><button id="next">Next event</button><span id="position"></span></div>
<div class="inspection"><section><h2>Source at this event</h2><div id="source" class="source"></div></section>
<section><h2>Reply ledger at the selected event</h2><div id="debt" class="debt"></div></section></div>
<h2>Thread states at each IPC event</h2><p class="muted">Choice index marks execution order. Select a row to see the C source and response ownership.</p>
<p class="muted mobilehint">Scroll the state table horizontally to see every thread.</p>
<details><summary>Channel and connection setup</summary><div class="scroll"><table><tbody id="setup"></tbody></table></div></details>
<div class="scroll"><table class="timeline"><thead id="head"></thead><tbody id="events"></tbody></table></div>
<details><summary>Exploration scope and replay</summary><p>Only the declared threads and modeled IPC boundaries are explored. Shared-memory races, priority inheritance, timers, resource managers and target timing are outside this model. Local name lookup omits the QNX connection handshake.</p><p><code id="replay-command"></code> reruns the compiled C. The buttons on this page step through a recorded trace.</p><pre id="choices"></pre></details>
<footer><span id="scenario"></span> Payloads are test inputs. Outcomes and counts come from actual host executions.</footer></main>
<script type="application/json" id="data">DATA</script><script>
const data=JSON.parse(document.getElementById('data').textContent), $=id=>document.getElementById(id);
const esc=s=>String(s).replace(/[&<>\"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','\"':'&quot;',"'":'&#39;'}[c]));
let trace=data.trace,cursor=0;
for(const key of Object.keys(data.exemplars)){const o=document.createElement('option');o.value=key;o.textContent=key.replaceAll('_',' ');$('case').append(o)}
$('case').value=Object.keys(data.exemplars).find(k=>JSON.stringify(data.exemplars[k])===JSON.stringify(trace))||Object.keys(data.exemplars)[0];
function update(){
 $('verdict').textContent=trace.finding.replaceAll('_',' ');$('reason').textContent=trace.reason;
 const scope=data.case_meta?.[$('case').value]||data;
 $('coverage').textContent=`${scope.schedules} unique schedules · ${scope.complete?'Complete within declared bounds':'Run limit reached; exploration incomplete'} · ${scope.max_steps} choices per run · ${(scope.elapsed_ms/1000).toFixed(2)} s total host time`;
 $('scenario').textContent=scope.scenario||`Test program: ${scope.binary}.`;
 $('cursor').max=Math.max(0,trace.events.length-1);$('cursor').value=cursor;$('position').textContent=`${cursor+1} / ${trace.events.length}`;
 $('head').innerHTML='<tr><th>Choice</th><th>Operation</th>'+trace.threads.map(t=>'<th>'+esc(t)+'</th>').join('')+'</tr>';
 const location=e=>e?.line>0?`${e.file}:${e.line}`:'thread entry';
 const loc=e=>'<code class="loc" title="'+esc(location(e))+'">'+esc(e?.line>0?`${String(e.file).split('/').pop()}:${e.line}`:'thread entry')+'</code>';
 const row=(e,i)=>'<tr tabindex="0" data-i="'+i+'" class="'+(i===cursor?'selected':'')+'"><td>'+e.step+'</td><td><code>'+esc(e.op)+'</code><br><span class="muted">'+(e.thread>=0?esc(trace.threads[e.thread]):'setup')+' · rcvid '+e.rcvid+'</span><br>'+loc(e)+'</td>'+e.states.map(s=>'<td>'+esc(s)+'</td>').join('')+'</tr>';
 $('events').innerHTML=trace.events.map((e,i)=>e.thread>=0?row(e,i):'').join('');
 $('setup').innerHTML=trace.events.map((e,i)=>e.thread<0?row(e,i):'').join('');
 const selected=trace.events[cursor],lines=scope.sources?.[selected.file]||data.sources?.[selected.file];
 $('source').innerHTML='<strong>'+loc(selected)+' · '+esc(selected.op)+'</strong>'+(lines&&selected.line>0?'<pre>'+lines.map((s,i)=>({s,i})).filter(x=>Math.abs(x.i+1-selected.line)<=3).map(x=>x.i+1===selected.line?'<mark>'+esc(`${x.i+1}  ${x.s}`)+'</mark>':esc(`${x.i+1}  ${x.s}`)).join(String.fromCharCode(10))+'</pre>':'<p class="event-note">Declared thread entry. Select a receive, reply or exit to inspect its source.</p>');
 const debt=new Map();for(const e of trace.events.slice(0,cursor+1)){if(e.op==='RECEIVED'){const identity=trace.debt.find(d=>d.rcvid===e.rcvid);debt.set(e.rcvid,{sender:identity?.sender,receiver:identity?.receiver,closed:false,deferred:false,opened:e.step,receive:e})}if((e.op==='MsgReply'||e.op==='MsgError')&&e.value===0&&debt.has(e.rcvid))debt.get(e.rcvid).closed=true;if(e.op==='DEFER'&&debt.has(e.rcvid))debt.get(e.rcvid).deferred=true;if(e.op==='EXIT')for(const d of debt.values())if(d.receiver===e.thread)d.exit=e;}
 $('debt').innerHTML=debt.size?'<div class="scroll"><table><thead><tr><th>rcvid</th><th>Receive source</th><th>Receiver exit</th><th>Sender</th><th>Status</th></tr></thead><tbody>'+[...debt].map(([id,d])=>'<tr><td>'+id+'</td><td>'+loc(d.receive)+'<br>choice '+d.opened+'</td><td>'+(d.exit?loc(d.exit):'still active')+'</td><td>'+esc(trace.threads[d.sender]||'sender')+'</td><td>'+(d.closed?'closed':d.deferred?'pending, delegated':'open')+'</td></tr>').join('')+'</tbody></table></div>':'<p class="empty">No ordinary message has been received yet. Pulses need no reply.</p>';
 $('choices').textContent=trace.choices.map(c=>c.selected).join(',');
 $('replay-command').textContent=`./srr-explore replay build/${scope.binary} ${scope.evidence||'report.json'}`;
}
function select(i){cursor=Math.max(0,Math.min(trace.events.length-1,i));update()}
$('cursor').oninput=e=>select(Number(e.target.value));$('prev').onclick=()=>select(cursor-1);$('next').onclick=()=>select(cursor+1);
$('events').onclick=e=>{const r=e.target.closest('[data-i]');if(r)select(Number(r.dataset.i))};
$('events').onkeydown=e=>{if(e.key==='Enter'||e.key===' '){e.preventDefault();const r=e.target.closest('[data-i]');if(r)select(Number(r.dataset.i))}};
$('case').onchange=()=>{trace=data.exemplars[$('case').value];cursor=trace.events.length-1;update()};
$('download').onclick=()=>{const scope=data.case_meta?.[$('case').value]||data,b=new Blob([JSON.stringify({...scope,trace},null,2)],{type:'application/json'}),u=URL.createObjectURL(b),a=document.createElement('a');a.href=u;a.download='schedule.json';a.click();setTimeout(()=>URL.revokeObjectURL(u),1000)};
cursor=trace.events.length-1;update();
</script></html>""".replace("CSS", CSS).replace("DATA", data)
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    Path(path).write_text(page)
