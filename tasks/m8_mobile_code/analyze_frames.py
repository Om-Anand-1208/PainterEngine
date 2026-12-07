"""Parse explicit PAINTER_FRAME kind=... ms=... records; no FPS from GPU timestamps."""
import argparse,json,math,re,statistics,pathlib
PAT=re.compile(r"\bPAINTER_FRAME kind=(wall|gpu) ms=([^\s]+)")
def summarize(values,budget):
    if not values: return None
    if budget<=0 or not math.isfinite(budget) or any(not math.isfinite(v) or v<0 for v in values):
        raise ValueError("invalid durations")
    v=sorted(values)
    def q(p):return v[max(0,math.ceil(p*len(v))-1)]
    return dict(count=len(v),median_ms=statistics.median(v),p95_ms=q(.95),p99_ms=q(.99),
                max_ms=v[-1],mean_ms=statistics.mean(v),over_budget_fraction=sum(x>budget for x in v)/len(v))
def analyze(text,fps=30):
    if not math.isfinite(fps) or fps<=0:raise ValueError("invalid fps")
    series={"wall":[],"gpu":[]}
    windows=[]
    for line in text.splitlines():
        if "PAINTER_SUMMARY " not in line:continue
        tokens=dict(t.split("=",1) for t in line.split("PAINTER_SUMMARY ",1)[1].split() if "=" in t)
        if tokens.get("kind") not in series:continue
        windows.append({"kind":tokens["kind"],"count":int(tokens["n"]),
                        **{k:float(tokens[k]) for k in ("median","p95","p99","max","miss","mean")}})
        if windows[-1]["count"]<=0 or any(not math.isfinite(windows[-1][k]) or windows[-1][k]<0 for k in ("median","p95","p99","max","miss","mean")):
            raise ValueError("invalid summary")
    for k,v in PAT.findall(text):series[k].append(float(v))
    return {"target_fps":fps,"budget_ms":1000/fps,
            "reported_windows":windows, **{k:summarize(v,1000/fps) for k,v in series.items()}}
if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("log");p.add_argument("--fps",type=float,default=30)
    a=p.parse_args(); print(json.dumps(analyze(pathlib.Path(a.log).read_text(),a.fps),indent=2))
