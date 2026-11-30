import hashlib,json,pathlib,sys
out=pathlib.Path(sys.argv[1])
decoder=json.JSONDecoder()
for mode in ("jit","interpreter"):
    basis=out/f"wasm-{mode}/report.json"
    report=json.loads(basis.read_text())
    for i,row in enumerate(report["cases"],1):
        observed=row["observed"]
        events=[]
        for line in observed["serial"].split("\n"):
            _,mark,tail=line.partition("M5_BROWSER_PROBE ")
            if not mark: continue
            try:
                event,_=decoder.raw_decode(tail)
                events.append(event)
            except ValueError:
                continue
        errors=[e for e in events if e["kind"]=="servo-error"]
        commands=[e for e in events if e["kind"]=="servo-command"][:8]
        reached=[]
        for idx, cmd in enumerate(commands):
            upper=commands[idx+1]["seq"] if idx+1<len(commands) else float("inf")
            reached.append(next((e for e in events if e["kind"]=="servo-readback" and cmd["seq"]<e["seq"]<upper
                and (e["yaw_raw"],e["pitch_raw"])==(cmd["yaw_raw"],cmd["pitch_raw"])),None))
        ok=(not errors and [e["pose"] for e in commands]==[0,1,2,3]*2 and all(reached)
            and len(row.get("workersBefore",[]))==1 and row["workersAfter"]==[]
            and observed["create"]["jit"]==(mode=="jit") and not row["errors"]
            and row["inputSha256"]==row["runtimeFlashSha256"]=="407f6260400da1b0d10d2374917c7eabd43e6b3bed614afcb97a8d09a7f4af18")
        row["rawHarnessVerdict"]=row["status"]
        row["status"]="PASS" if ok else "FAIL"
        row["motion"]=dict(commands=commands,reached=reached,errors=errors)
        print(mode,i,row["rawHarnessVerdict"],row["status"],[e and e["seq"] for e in reached])
    report["rawSha256"]=hashlib.sha256(basis.read_bytes()).hexdigest()
    (out/f"wasm-{mode}/recheck.json").write_text(json.dumps(report,indent=2)+"\n")
