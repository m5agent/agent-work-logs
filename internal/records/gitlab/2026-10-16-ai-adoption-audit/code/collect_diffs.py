#!/usr/bin/env python3
from __future__ import annotations
import concurrent.futures as cf
import hashlib
import json
import subprocess
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
RAW = ROOT / "work" / "audit" / "raw"
DIFF_CACHE = RAW / "_diffs"
SAMPLES = ROOT / "work" / "audit" / "samples"
HOST = os.environ.get("GLAB_HOST")
if not HOST:
    raise SystemExit("set GLAB_HOST to the internal GitLab host before running")
DIFF_CACHE.mkdir(parents=True, exist_ok=True)
SAMPLES.mkdir(parents=True, exist_ok=True)

def cache_file(pid, sha):
    return DIFF_CACHE / (hashlib.sha1(f"{pid}:{sha}".encode()).hexdigest()[:20] + ".json")

def fetch(pid: int, sha: str, retries=3):
    f = cache_file(pid, sha)
    if f.exists():
        try:
            return json.loads(f.read_text())
        except Exception:
            pass
    url = f"projects/{pid}/repository/commits/{sha}/diff?per_page=100&unidiff=false"
    err = None
    for i in range(retries):
        try:
            p = subprocess.run(["glab", "api", "--hostname", HOST, url], text=True, capture_output=True, timeout=120)
            if p.returncode != 0:
                raise RuntimeError((p.stderr or p.stdout).strip()[:500])
            d = json.loads(p.stdout)
            f.write_text(json.dumps(d, ensure_ascii=False))
            return d
        except Exception as e:
            err = e
            if i < retries - 1:
                time.sleep(1.2 * (i + 1))
    return {"_error": str(err)}

def main():
    plan = json.loads((ROOT / "work" / "audit" / "sample-plan.json").read_text())
    jobs = []
    meta = {}
    for pid_s, commits in plan.items():
        pid = int(pid_s)
        meta[pid] = {c["sha"]: c for c in commits}
        for c in commits:
            jobs.append((pid, c["sha"]))
    results = {}
    with cf.ThreadPoolExecutor(max_workers=6) as ex:
        futs = {ex.submit(fetch, pid, sha): (pid, sha) for pid, sha in jobs}
        done = 0
        for fut in cf.as_completed(futs):
            pid, sha = futs[fut]
            done += 1
            d = fut.result()
            results[(pid, sha)] = d
            if done % 25 == 0 or done == len(jobs):
                print(f"diffs={done}/{len(jobs)}", flush=True)
    for pid, commits in meta.items():
        out = []
        for sha, meta_c in commits.items():
            d = results.get((pid, sha), [])
            files = d if isinstance(d, list) else []
            out.append({
                **meta_c,
                "files": [
                    {
                        "old_path": x.get("old_path"),
                        "new_path": x.get("new_path"),
                        "new_file": x.get("new_file", False),
                        "deleted_file": x.get("deleted_file", False),
                        "renamed_file": x.get("renamed_file", False),
                        "diff_chars": len(x.get("diff") or ""),
                        "binary": "Binary files" in (x.get("diff") or "") or x.get("diff") is None,
                    }
                    for x in files if isinstance(x, dict)
                ],
                "error": d.get("_error") if isinstance(d, dict) else None,
                "diff_file_count": len(files) if isinstance(files, list) else 0,
            })
        (SAMPLES / f"{pid}.json").write_text(json.dumps(out, ensure_ascii=False, indent=2))
    print(f"sample_repos={len(meta)} sample_commits={len(jobs)} errors={sum(1 for d in results.values() if isinstance(d, dict))}")

if __name__ == "__main__":
    main()
