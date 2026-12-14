#!/usr/bin/env python3
"""Rebuild the suite and mechanically derive mutants. All counts come from execution."""
from pathlib import Path
import argparse
import difflib
import hashlib
import importlib.machinery
import importlib.util
import json
import os
import platform
import subprocess
import sys
ROOT = Path(__file__).resolve().parents[1]
loader = importlib.machinery.SourceFileLoader("explorer", str(ROOT / "srr-explore"))
spec = importlib.util.spec_from_loader(loader.name, loader); X = importlib.util.module_from_spec(spec); loader.exec_module(X)
OUT = ROOT / "evidence"

def save(name, value):
    (OUT / (name + ".json")).write_text(json.dumps(value, indent=2) + "\n")

def compile_run(test, binary, args=(), initial=(), bound=3000):
    result = X.explore(binary, args, max_runs=bound, initial=initial)
    save(test, result)
    return result

def suite():
    OUT.mkdir(exist_ok=True)
    binary = X.build(ROOT / "tests/scenarios.c", ROOT / "build/scenarios")
    rows=[]
    for name in ["reply", "error", "pulse", "pulse-only", "short-pulse", "errors", "named", "trunc", "delay", "delegate", "unresolved", "cycle", "priority", "pulse-filter", "delegate-cycle-escape"]:
        prefix = (1,1,2,2) if name in ("priority","pulse-filter") else ()
        if name=="delegate-cycle-escape":prefix=(1,1,0,0,0,0)
        result = compile_run(name, binary, [name], prefix, 12000 if name=="delay" else 3000)
        rows.append({"case":name, "outcomes":result["outcomes"], "schedules":result["schedules"],
                     "complete":result["complete"], "elapsed_ms":result["elapsed_ms"],
                     "max_runs":result["max_runs"],"max_steps":result["max_steps"],"frontier":result["frontier"],
                     "shortest_choices":result["shortest_observed_choices"], "checks":result["trace"]["checks"]})
        print(name, result["schedules"], result["outcomes"], "complete", result["complete"], flush=True)
    normal = [r for r in rows if r["case"] in ("delay","delegate")]
    false_positives = sum(sum(n for k,n in r["outcomes"].items() if k in ("missing_reply","send_cycle","pulse_reply")) for r in normal)
    # Conformance assertions are individual SRR_CHECK sites. Each passed in all explored executions.
    conform = [r for r in rows if r["case"] not in ("delay","delegate","unresolved","cycle","delegate-cycle-escape")]
    assertions=sum(r["checks"] for r in conform)
    return rows, {"cases":len(conform), "assertions":assertions,
                  "passed":assertions if all(set(r["outcomes"])=={"ok"} for r in conform) else None,
                  "normal_cases":len(normal),"normal_schedules":sum(r["schedules"] for r in normal),"false_positives":false_positives}

def mutations():
    source=(ROOT / "examples/sensor.c").read_text()
    versions={"sensor":source,
              "alarm":source.replace("request < 0","request == 42").replace("int request = -1;","int request = 42;").replace('MsgReply(rcvid, 7, "sensor-error", 13);','MsgError(rcvid, EINVAL);'),
              "robot":source.replace("request < 0","request & 1").replace("int request = -1;","int request = 3;").replace('MsgReply(rcvid, 7, "sensor-error", 13);','MsgReply(rcvid, 3, NULL, 0);')}
    versions["pipeline"] = (ROOT / "examples/pipeline.c").read_text()
    gen=ROOT / "examples/generated";gen.mkdir(parents=True,exist_ok=True)
    baseline=[];mutants=[]
    for name,text in versions.items():
        path=gen/(name+".c");path.write_text(text);binary=X.build(path,ROOT/"build"/name)
        for mode in ("message","pulse"):
            r=compile_run(name+"-normal-"+mode,binary,["pulse"] if mode=="pulse" else [], bound=12000 if name=="pipeline" else 3000)
            baseline.append({"program":name,"mode":mode,"schedules":r["schedules"],"outcomes":r["outcomes"],"complete":r["complete"]})
        line=next(l for l in text.splitlines() if "/* MUTATE_REPLY */" in l)
        variants={"delete_reply":text.replace(line,"            SRR_RETURN(); /* mechanically deleted reply */"),
                  "reply_to_pulse":text.replace('(void)msg.pulse.value.sival_int; /* MUTATE_PULSE */','MsgReply(rcvid, 0, NULL, 0); /* inserted pulse reply */'),
                  "reverse_direction":text.replace(line,'            MsgSend(callback_coid, &request, sizeof request, NULL, 0);\n'+line)}
        for operator,mutant in variants.items():
            mname=name+"-"+operator;mpath=gen/(mname+".c");mpath.write_text(mutant)
            (OUT/(mname+".diff")).write_text(''.join(difflib.unified_diff(text.splitlines(True),mutant.splitlines(True),fromfile=name+".c",tofile=mname+".c")))
            binary=X.build(mpath,ROOT/"build"/mname);args=["pulse"] if operator=="reply_to_pulse" else []
            r=compile_run(mname,binary,args)
            expected={"delete_reply":"missing_reply","reply_to_pulse":"pulse_reply","reverse_direction":"send_cycle"}[operator]
            got=expected in r["outcomes"]
            replay=X.run(binary,args,[c["selected"] for c in r["trace"]["choices"]],60)
            mutants.append({"program":name,"operator":operator,"expected":expected,"detected":got,
                            "outcomes":r["outcomes"],"schedules":r["schedules"],"complete":r["complete"],
                            "elapsed_ms":r["elapsed_ms"],"witness_choices":r["shortest_observed_choices"],
                            "replay_matches":X.digest(replay)==X.digest(r["trace"])})
            print(mname,r["schedules"],r["outcomes"],flush=True)
    X.write_report(json.loads((OUT/"sensor-delete_reply.json").read_text()),OUT/"report.html")
    return baseline,mutants

def official(private):
    # These compact excerpts remain in private data/. The public repo ships original reimplementations.
    client=(private/"qnx-client-code_1.c.txt").read_text()
    server=(private/"qnx-server-code_0.c.txt").read_text()
    expected=("9f5ee616c172f1eef666e9a37a7bd2204c4572a600ff2853c7f105542f0e5a40",
              "b92a96b268d8e05184bb8ba8858e70d2daeb4e72afff766c7573cce74caec54f")
    if tuple(hashlib.sha256(t.encode()).hexdigest() for t in (client,server))!=expected:
        raise ValueError("Official excerpts differ from the recorded originals; inspect before adapting")
    adapted_client=client.replace('#include <sys/neutrino.h>', '#include "srr.h"\n#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\nstatic int host_chid;\nstatic void *client(void *unused) {\n(void)unused;')
    adapted_client=adapted_client.replace('ConnectAttach (0, 77, 1, 0, 0)','ConnectAttach (0, getpid(), host_chid, 0, 0)').replace('Process ID 77 returns','Host example server returns')+'\nreturn NULL;\n}\n'
    adapted_server=server.replace('#include <sys/neutrino.h>','#include "srr.h"\n#include <stdio.h>\n#include <string.h>\nstatic int host_chid;').replace('...','')
    adapted_server=adapted_server.replace('void server (void)','static void *server (void *unused)').replace('{\n    int','{\n    (void)unused;\n    int',1)
    adapted_server=adapted_server.replace('chid = ChannelCreate (0);','chid = host_chid;').replace('while (1) {','for (int iteration = 0; iteration < 1; iteration++) {')
    adapted_server=adapted_server.rstrip()[:-1]+'    return NULL;\n}\n'
    # Both snippets keep their own globals confined inside their functions; one shared harness supplies a channel.
    combined=adapted_server+adapted_client.replace('static int host_chid;\n','')+'''
int main(void) { host_chid=ChannelCreate(0);srr_bind(host_chid,0);
 srr_thread t[]={{"official-server",server,NULL,10},{"official-client",client,NULL,10}};return srr_run(t,2);}
'''
    path=ROOT/"build/official.c";path.write_text(combined);binary=X.build(path,ROOT/"build/official")
    result=compile_run("official-pair",binary)
    diffs=[]
    private_evidence=ROOT/"build/official-adaptation";private_evidence.mkdir(parents=True,exist_ok=True)
    for name,raw,new in [("client",client,adapted_client),("server",server,adapted_server)]:
        changed=added=removed=0
        for op,a,b,c,d in difflib.SequenceMatcher(None,raw.splitlines(),new.splitlines()).get_opcodes():
            if op!="equal":added+=d-c;removed+=b-a;changed+=max(b-a,d-c)
        (private_evidence/(name+".diff")).write_text(''.join(difflib.unified_diff(raw.splitlines(True),new.splitlines(True),fromfile="QNX-"+name,tofile="host-"+name)))
        diffs.append({"example":name,"original_lines":len(raw.splitlines()),"adapted_lines":len(new.splitlines()),"added_lines":added,"removed_lines":removed,"changed_or_added_lines":changed,
                      "sha256_original":hashlib.sha256(raw.encode()).hexdigest()})
    return {"excerpts":diffs,"outcomes":result["outcomes"],"schedules":result["schedules"],"complete":result["complete"],"stdout":result["trace"]["stdout"]}

def main():
    parser=argparse.ArgumentParser(description="Run original offline fixtures; optional separately supplied official excerpts")
    parser.add_argument("--official-dir",type=Path,help="Private directory containing the two permitted documentation excerpts; no download is performed")
    options=parser.parse_args()
    os.chdir(ROOT)
    rows,conformance=suite();baseline,mutants=mutations()
    samples=official(options.official_dir.resolve()) if options.official_dir else None
    if samples:save("official-measurement",samples)
    result={"host":platform.platform(),"python":platform.python_version(),"compiler":subprocess.check_output([os.environ.get("CC","cc"),"--version"],text=True).splitlines()[0],
            "conformance":conformance,"scenarios":rows,"baseline":baseline,"mutants":mutants,"official":samples,
            "mutation_programs":len({m["program"] for m in mutants}),"mutation_operators":len({m["operator"] for m in mutants}),
            "mutant_count":len(mutants),"detected":sum(m["detected"] for m in mutants),"missed":sum(not m["detected"] for m in mutants)}
    save("results",result)
    print("Saved evidence/results.json",flush=True)

if __name__=="__main__":main()
