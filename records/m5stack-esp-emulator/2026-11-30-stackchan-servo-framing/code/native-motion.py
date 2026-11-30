import concurrent.futures
import hashlib
import json
import pathlib
import subprocess
import sys

root=pathlib.Path(sys.argv[1])
def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()
def poses(data):
    events=[]
    for line in data.decode("utf-8","replace").splitlines():
        if "M5_BROWSER_PROBE " in line:
            try: events.append(json.loads(line.split("M5_BROWSER_PROBE ",1)[1]))
            except ValueError: pass
    errors=[e for e in events if e["kind"]=="servo-error"]
    commands=[e for e in events if e["kind"]=="servo-command"][:8]
    readbacks=[e for e in events if e["kind"]=="servo-readback"]
    reached=[]
    for i, command in enumerate(commands):
        upper=commands[i+1]["seq"] if i+1<len(commands) else float("inf")
        reached.append(next((e for e in readbacks if command["seq"]<e["seq"]<upper and
            (e["yaw_raw"],e["pitch_raw"])==(command["yaw_raw"],command["pitch_raw"])),None))
    return dict(commands=commands,reached=reached,errors=errors,
        pass_motion=not errors and [e["pose"] for e in commands]==[0,1,2,3]*2 and all(reached))
def run(case):
    mode,trial=case
    name=f"{mode}-{trial:02}"
    log=root/"motion-native"/f"{name}.serial"
    err=root/"motion-native"/f"{name}.stderr"
    args=[str(root/"fork-native"),"--board","m5stack-stackchan","--boot","rom",
          "--flash-image",str(root/"motion.bin"),"--console","both","--max-seconds","18",
          "--no-dump"]
    if mode=="interpreter": args.append("--no-jit")
    with log.open("wb") as stdout, err.open("wb") as stderr:
        try: status=subprocess.run(args,stdout=stdout,stderr=stderr,timeout=200).returncode
        except subprocess.TimeoutExpired: status=124
    result=poses(log.read_bytes())
    return dict(name=name,exit=status,serial_sha256=sha(log),stderr_sha256=sha(err),**result)
if __name__=="__main__":
    assert sha(root/"motion.bin")=="407f6260400da1b0d10d2374917c7eabd43e6b3bed614afcb97a8d09a7f4af18"
    (root/"motion-native").mkdir(exist_ok=True)
    with concurrent.futures.ThreadPoolExecutor(max_workers=3) as pool:
        futures=[pool.submit(run,(mode,i)) for i in range(1,11) for mode in ("jit","interpreter")]
        for future in concurrent.futures.as_completed(futures):
            print(json.dumps(future.result()),flush=True)
