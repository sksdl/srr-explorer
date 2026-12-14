#!/usr/bin/env python3
"""Independently check saved trace identities, conformance events and numeric totals."""
import hashlib
import importlib.machinery
import importlib.util
import json
from pathlib import Path
import re
ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/"evidence"

def main():
    checked=[]
    def check(value, label):
        if not value:raise AssertionError(label)
        checked.append(label)
    r=json.loads((OUT/"results.json").read_text())
    check(r["mutant_count"]==r["mutation_programs"]*r["mutation_operators"],"programs times operators")
    check(r["detected"]+r["missed"]==r["mutant_count"],"mutation totals")
    check(len(r["mutants"])==len({(m["program"],m["operator"]) for m in r["mutants"]}),"unique mutation matrix")
    for m in r["mutants"]:
        report=json.loads((OUT/(m["program"]+"-"+m["operator"]+".json")).read_text())
        check(report["schedules"]==sum(report["outcomes"].values()),"outcome sum "+m["program"]+m["operator"])
        check(m["detected"]==(m["expected"] in report["outcomes"]),"mutation finding "+m["program"]+m["operator"])
        check(m["replay_matches"],"replay "+m["program"]+m["operator"])
    assertions=0
    normal_schedules=0
    for row in r["scenarios"]:
        d=json.loads((OUT/(row["case"]+".json")).read_text())
        check(d["complete"] and not d["frontier"],"completed frontier "+row["case"])
        check(d["schedules"]==sum(d["outcomes"].values()),"schedule total "+row["case"])
        check(all(row[k]==d[k] for k in ("schedules","max_runs","max_steps","frontier")),"summary bounds "+row["case"])
        for exemplar in d["exemplars"].values():
            check(all(c["selected"] in c["ready"] for c in exemplar["choices"]),"runnable choices "+row["case"])
            events=[e for e in exemplar["events"] if e["op"]=="CHECK"]
            check(len(events)==exemplar["checks"] and all(e["value"]==1 for e in events),"actual check events "+row["case"])
            for debt in exemplar["debt"]:
                received=[e for e in exemplar["events"] if e["op"]=="RECEIVED" and e["rcvid"]==debt["rcvid"]]
                closed=[e for e in exemplar["events"] if e["op"] in ("MsgReply","MsgError") and e["rcvid"]==debt["rcvid"] and e["value"]==0]
                check(len(received)==1 and debt["closed"]==bool(closed),"ledger identity "+row["case"]+str(debt["rcvid"]))
        if row["case"] not in ("delay","delegate","unresolved","cycle","delegate-cycle-escape"):assertions+=row["checks"]
        if row["case"] in ("delay","delegate"):
            normal_schedules+=row["schedules"]
            check(set(row["outcomes"])=={"ok"},"normal delegation/delay "+row["case"])
        if row["case"]=="delegate-cycle-escape":
            check(set(row["outcomes"])=={"ok"},"delegated worker escapes apparent owner cycle")
            check(any(e["states"]==["SEND-blocked","REPLY-blocked","READY"] for e in d["trace"]["events"]),"worker remains runnable during owner cycle")
    check(assertions==r["conformance"]["assertions"]==r["conformance"]["passed"],"conformance count from events")
    check(normal_schedules==r["conformance"]["normal_schedules"],"normal schedule count")
    check(r["conformance"]["false_positives"]==0,"normal false positives")
    for base in r["baseline"]:check(set(base["outcomes"])=={"ok"} and base["complete"],"baseline "+base["program"]+base["mode"])
    if r["official"]:
        for e in r["official"]["excerpts"]:
            check(e["adapted_lines"]-e["original_lines"]==e["added_lines"]-e["removed_lines"],"official line arithmetic "+e["example"])
        check(r["official"]["outcomes"]=={"ok":r["official"]["schedules"]},"official pair execution")
    result={"passed":len(checked),"checks":checked,"results_sha256":hashlib.sha256((OUT/"results.json").read_bytes()).hexdigest()}
    (OUT/"verification.json").write_text(json.dumps(result,indent=2)+"\n")
    print("Independent trace checks:",len(checked),"passed")

if __name__=="__main__":main()
