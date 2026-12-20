"""Compare confirmed choices within matching runs. Output is descriptive only."""
import argparse
from collections import defaultdict
import hashlib
import json
import pathlib

TARGETS = ["item_bloodstone", "item_dc_trident", "item_octarine_core"]


def load_runs(files):
    seen = set()
    for path in files:
        for line in path.read_text(encoding="utf-8-sig", errors="replace").splitlines():
            try:
                r = json.loads(line)
            except ValueError:
                continue
            if not isinstance(r, dict) or r.get("result") not in ("win", "loss"):
                continue
            key = hashlib.sha256(json.dumps(r, sort_keys=True).encode()).digest()
            if key not in seen:
                seen.add(key)
                yield r


def rows(runs):
    for r in runs:
        final = int(r.get("max_round") or r.get("round") or 0)
        won = r["result"] == "win"
        if not final or (won and final < 14) or r.get("choices_truncated"):
            continue
        used = set()
        for e in r.get("choices") or []:
            rd = int(e.get("round") or 0)
            if not rd or rd > final or not e.get("acquisition_confirmed"):
                continue
            pool = tuple(sorted(set(e.get("offered_ids") or [])))
            pick = e.get("confirmed_id")
            if len(pool) < 2 or pick not in pool or pick != e.get("selected_id"):
                continue
            inv = tuple(sorted(e.get("current_inventory") or []))
            cohort = (r["hero"], str(r.get("difficulty")), e.get("script_version") or r.get("version"),
                      rd, e.get("room"), e.get("decision_kind"), pool, inv)
            if cohort in used:
                continue
            used.add(cohort)
            survived = None if final < rd + 3 and won and final < rd + 2 else int(
                final >= rd + 3 or (won and final >= rd + 2))
            if rd >= 14:
                survived = None
            for option in pool:
                if option in inv:
                    continue
                yield cohort, option, pick == option, survived, int(won), bool(e.get("trial"))


def rate(values):
    v = [x for x in values if x is not None]
    return {"success": sum(v), "n": len(v), "pct": round(100*sum(v)/len(v), 2) if v else None}


def summarize(runs):
    groups = defaultdict(lambda: [[], []])
    arms = defaultdict(dict)
    for cohort, opt, picked, survived, win, trial in rows(runs):
        groups[cohort, opt][int(picked)].append((survived, win))
    for r in runs:
        if str(r.get("difficulty")) != "5" or not str(r.get("hero")).endswith("venomancer"):
            continue
        if r["result"] == "win" and int(r.get("round") or 0) < 14:
            continue
        arm = {e.get("trial") for e in r.get("choices") or [] if e.get("decision_kind") == "item"}
        if len(arm) == 1 and None not in arm:
            arms[str(arm.pop())][(r.get("started"), r.get("hero"))] = int(r["result"] == "win")
    matched = []
    for (key, option), (skip, take) in groups.items():
        if not skip or not take:
            continue
        row = {"cohort":key, "option":option, "sample_minimum":min(len(skip),len(take))>=10 and len(skip)+len(take)>=30}
        for name, group in (("picked",take), ("other_confirmed",skip)):
            row[name] = {"next_two_cleared":rate(x[0] for x in group), "win":rate(x[1] for x in group)}
        matched.append(row)
    late = [r for r in runs if str(r.get("difficulty"))=="5" and str(r.get("hero")).endswith("venomancer")
            and int(r.get("round") or 0)==15 and r.get("items")]
    return {"runs":len(runs), "eligible_observations":sum(len(x)+len(y) for x,y in groups.values()),
            "matched":matched, "trial_wr_descriptive":{k:rate(v.values()) for k,v in arms.items()},
            "venomancer5_round15_snapshot_only":{k: [rate(int(r["result"]=="win") for r in late
             if (k in r["items"]) == present) for present in (True, False)] for k in TARGETS},
            "automatic_overrides":[]}


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("files",type=pathlib.Path,nargs="+")
    print(json.dumps(summarize(list(load_runs(parser.parse_args().files))),ensure_ascii=False,indent=2))
