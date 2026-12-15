import json, sys, tempfile
from pathlib import Path
sys.path.insert(0,str(Path(sys.argv[1])/'tools/dogwalk-mcp'))
from dogwalk_mcp import DogWalkRepository,handle_request
with tempfile.TemporaryDirectory() as d:
 repo=DogWalkRepository(Path(d))
 data={"phone_home_modules":[{"kind":"quickActions","enabled":True,"shape":"square"},{"kind":"dogProfileMini","columnSpan":1,"enabled":True,"shape":"chamfered"},{"kind":"footprintsMini","columnSpan":1,"enabled":True,"shape":"rounded"},{"kind":"weatherPawTip","enabled":False}],
       "navigation_tabs":[{"kind":t,"enabled":t in ("walks","settings")} for t in ["walks","footprints","dogs","settings"]],
       "phone_chrome":{"homeTitle":"晨间散步","quickActionButtons":[{"action":"startWalk","prominent":True,"shape":"capsule"}]}}
 r=handle_request(repo,{"jsonrpc":"2.0","id":25,"method":"tools/call","params":{"name":"propose_ui_layout","arguments":data}})
 assert not r['result'].get('isError')
 file,=list((Path(d)/"inbox").glob("*.json"))
 spec=json.loads(file.read_text())['uiLayout']
 assert not (Path(d)/'ui_layout.json').exists()
 Path(sys.argv[2]).write_text(json.dumps(spec, ensure_ascii=False,indent=2)+'\n')
 print("MCP proposed one inbox layout without overwriting the current layout.")
