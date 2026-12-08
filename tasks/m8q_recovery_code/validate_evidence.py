"""Validate an explicitly generated M8Q-R failure matrix, not raw device logs.
Usage: python3 validate_evidence.py report.json
See EVIDENCE_SCHEMA.md. This checks bookkeeping, not independent GPU correctness.
"""
import argparse
import json
from pathlib import Path

def validate(doc):
    errors=[]
    for field in ("commit","apk_sha256","device"):
        if not isinstance(doc.get(field),str) or not doc[field]:
            errors.append("missing "+field)
    rows=doc.get("cases",[])
    if not isinstance(rows,list) or not rows:
        return errors+["missing cases"]
    ids=set(); transitions=set(); successes=set()
    for row in rows:
        tag=str(row.get("id",""))
        if not tag or tag in ids: errors.append("missing or duplicate case id: "+tag)
        ids.add(tag)
        old,new=row.get("before"),row.get("requested")
        if not isinstance(old,dict) or not isinstance(new,dict):
            errors.append(tag+": malformed configuration");continue
        if not all(k in old and k in new for k in ("scale","shadow","tier","fps","clouds","water")):
            errors.append(tag+": incomplete configuration");continue
        key=(old["tier"],new["tier"])
        if row.get("kind")=="injected":
            transitions.add(key)
            if row.get("injection_reached") is not True: errors.append(tag+": injection not reached")
            if row.get("result")!="rejected": errors.append(tag+": injection not rejected")
            if row.get("after")!=old: errors.append(tag+": active config changed")
            if row.get("saved_after")!=row.get("saved_before"): errors.append(tag+": saved config changed")
        elif row.get("kind")=="success":
            successes.add(key)
            if row.get("result")!="committed" or row.get("after")!=new:
                errors.append(tag+": success not committed")
        else: errors.append(tag+": unknown kind")
        if row.get("wsi_before")!=row.get("wsi_after") or not row.get("wsi_before"):
            errors.append(tag+": presentation generation changed")
        if row.get("pose_preserved") is not True: errors.append(tag+": pose not preserved")
        if not isinstance(row.get("frames_after"),int) or row["frames_after"]<120:
            errors.append(tag+": insufficient subsequent frames")
        if row.get("validation_errors")!=0:
            errors.append(tag+": validation not clean or missing")
    for key in [("medium","ultra"),("ultra","low"),("low","medium")]:
        if key not in transitions: errors.append("missing injection transition "+str(key))
        if key not in successes: errors.append("missing success transition "+str(key))
    return errors

if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("report",type=Path);a=p.parse_args()
    errors=validate(json.loads(a.report.read_text()))
    if errors: raise SystemExit("\n".join(errors))
    print("PASS: recorded transaction matrix meets bookkeeping contract")
