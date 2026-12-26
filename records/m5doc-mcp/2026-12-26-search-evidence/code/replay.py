"""Replay search over loopback HTTP using an immutable source tree and synthetic data."""
import ast
import hashlib
import io
import json
import os
import platform
import re
import socket
import subprocess
import sys
import tarfile
import tempfile
import threading
import time
from datetime import datetime, timezone
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from importlib.metadata import version
from pathlib import Path

RECORD = Path(__file__).resolve().parents[1]
PATCH = RECORD / "patches/0001-prioritize-product-matches.patch"
BASE = "4889e0d286ef637eb6541773e1cf18c3b55599c8"
PATCH_SHA = "bece367494342c5d244529259e4e2f0c906ed575c5fe7ec5da3587a8fbcb1c97"
HOST = socket.inet_ntoa(socket.INADDR_LOOPBACK.to_bytes(4, "big"))
MODULES = ["server.py", "rag.py", "ai_answer.py", "cloud_logging.py", "rate_limit.py", "mcp_config.py"]
TOOLS = ["knowledge_search", "knowledge_answer", "knowledge_feedback"]


def product(name, skus, text):
    return f"文档属性:产品信息\n产品名:{name} (SKU:{skus})\n分段标题:{name} 规格\n分段内容:{text}"


LINK = "[DemoS3 accessory](https://example.org/demo.pdf)"
ROWS = [
    product("Demo2", "D102", "DemoS3 compatible"),
    LINK,
    product("DemoS3-Lite", "D128-L", "B"),
    product("DemoS3", "D128/D128-V1B", "A"),
    "Document Type: Product\nProduct Name: Demo5 (SKU: D155/D155-A)\nSection: Ports",
    "文档属性：产品信息\r\n产品名：Demo7（SKU：D177／D177-A）\r\n分段内容：C",
]
EXACT = [
    ("M5Stack DemoS3的电源", 3),
    ("d128-v1b GPIO", 3),
    ("D128 spec", 3),
    ("DemoS3-Lite pinout", 2),
    ("D155-A ports", 4),
    ("D177-A接口", 5),
]
CONTROLS = [
    "DemoS3 vs Demo2", "比较 DemoS3 和 DemoS3-Lite", "DemoS3-Unknown", "D128-V1B-X",
    "DemoS30", "DemoS3+", "DemoS3 and DemoS3-Lite", "power",
]
IDENTIFIERS = ["M5Stack", "m5stack_api", "M5StackCoreS3", "vendor/m5stack-lib"]


class SyntheticProvider(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def do_POST(self):
        assert self.path == "/api/knowledge/collection/search_knowledge"
        body = json.loads(self.rfile.read(int(self.headers["Content-Length"])))
        assert body["limit"] == 10 and body["post_processing"]["rerank_switch"]
        query = body["query"]
        assert query == body["pre_processing"]["messages"][-1]["content"]
        filters = body.get("query_param", {}).get("doc_filter", {}).get("conds", [])
        self.server.calls.append((query, filters))
        pdf = filters == [4]
        unavailable = (query == "fixture_document_failure" and not pdf) or (
            query == "fixture_pdf_failure" and pdf
        )
        rows = [] if query == "fixture_empty" else (["PDF", "PDF"] if pdf else ROWS)
        data = {"result_list": [{"content": row} for row in rows]}
        packet = {"code": 27} if unavailable else {"code": 0, "data": data}
        payload = json.dumps(packet).encode()
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(payload)))
        self.end_headers()
        self.wfile.write(payload)


def exercise(client, url, calls):
    def rpc(method, params):
        reply = client.post(
            url + "/mcp",
            json={"jsonrpc": "2.0", "id": 1, "method": method, "params": params},
            headers={"Accept": "application/json, text/event-stream",
                     "MCP-Protocol-Version": "2025-11-25"},
            timeout=5,
        )
        reply.raise_for_status()
        return reply.json()["result"]

    def search(query, **options):
        result = rpc("tools/call", {
            "name": TOOLS[0], "arguments": {"query": query, **options},
        })
        text = result["content"][0]["text"]
        assert result["structuredContent"]["text"] == text
        if result.get("isError"):
            return None
        assert result["structuredContent"]["outcome"] == "success"
        return ast.literal_eval(text)["info"]

    health = client.get(url + "/health", timeout=4).json()["status"]
    names = [t["name"] for t in rpc("tools/list", {})["tools"]]
    assert health == "ok" and names == TOOLS

    def checked(query, **options):
        info = search(query, **options)
        assert all(info.count(row) == 1 for row in ROWS)
        assert info.split("\n---\n")[1] == LINK
        return info

    positions = []
    for query, index in EXACT:
        before = len(calls)
        rows = checked(query).split("\n", 1)[1].split("\n---\n")[:-1]
        assert len(calls) == before + 1
        positions.append(rows.index(ROWS[index]) + 1)
    stable = [checked(q).split("\n", 1)[1].split("\n---\n")[:-1] == ROWS for q in CONTROLS]
    retained = []
    for q in IDENTIFIERS:
        checked(q)
        retained.append(calls[-1][0] == q)
    info = checked("M5Stack DemoS3", is_chip=True, filter_type="product")
    assert ("M5Stack DemoS3", [4]) in calls[-2:] and ("DemoS3", [0, 1, 2]) in calls[-2:]
    total = len(EXACT) + len(CONTROLS) + len(IDENTIFIERS) + 1
    assert len(calls) == total + 1
    main = {
        "health": health, "tools": names, "mcp_calls": total, "provider_requests": len(calls),
        "expected_row_ranks": positions, "first_place": positions.count(1),
        "controls_unchanged": sum(stable), "identifiers_unchanged": sum(retained),
        "attachment_in_slot_two": total, "pdf_copies": info.count("PDF"),
        "document_filter": [0, 1, 2], "pdf_filter": [4],
    }

    # Independent checks, excluded from the 19-case comparison.
    empty = search("fixture_empty")
    failed = search("fixture_document_failure")
    pdf_only = search("fixture_document_failure", is_chip=True)
    docs_only = search("fixture_pdf_failure", is_chip=True)
    assert "PDF" in pdf_only and ROWS[0] in docs_only
    extra = {
        "mcp_calls": 4, "provider_requests": len(calls) - main["provider_requests"],
        "empty_notice": "未匹配到参考片段" in empty, "failure_is_error": failed is None,
        "surviving_source_retained": 2,
        "document_warning": "主知识库查询暂时不可用" in pdf_only,
        "pdf_warning": "芯片数据手册查询暂时不可用" in docs_only,
    }
    assert extra["provider_requests"] == 6
    return {"comparison": main, "additional": extra}


def serve():
    assert Path.cwd().parent == RECORD
    import requests
    import uvicorn
    sys.path.insert(0, os.getcwd())
    import rag
    import server

    assert not server.cloud_logger.config.enabled
    assert rag.g_knowledge_base_domain.startswith(HOST + ":")
    with ThreadingHTTPServer((HOST, 0), SyntheticProvider) as provider, socket.socket() as sock:
        provider.calls = []
        rag.g_knowledge_base_domain = f"{HOST}:{provider.server_port}"
        sock.bind((HOST, 0))
        url = f"http://{HOST}:{sock.getsockname()[1]}"
        app = uvicorn.Server(uvicorn.Config(server.app, log_level="error", access_log=False))
        stub = threading.Thread(target=provider.serve_forever, daemon=True)
        api = threading.Thread(target=app.run, kwargs={"sockets": [sock]}, daemon=True)
        stub.start()
        api.start()
        try:
            for _ in range(500):
                if app.started:
                    break
                time.sleep(.01)
            assert app.started
            with requests.Session() as client:
                client.trust_env = False
                return exercise(client, url, provider.calls)
        finally:
            app.should_exit = True
            api.join(timeout=4)
            provider.shutdown()
            stub.join(timeout=3)
            assert not api.is_alive() and not stub.is_alive()


def replay(repo):
    assert hashlib.sha256(PATCH.read_bytes()).hexdigest() == PATCH_SHA
    archive = subprocess.check_output([
        "git", "-C", repo, "archive", BASE, *MODULES, "tests", "README.md", "config.example.json",
    ])
    results = {
        "source": "synthetic MCP protocol and HTTP observations",
        "started_utc": datetime.now(timezone.utc).isoformat(),
        "base": BASE, "patch_sha256": PATCH_SHA,
        "runtime": [platform.system(), platform.machine(), platform.python_version()],
        "packages": {name: version(name) for name in ["mcp", "volcengine", "requests", "uvicorn"]},
    }
    with tempfile.TemporaryDirectory(dir=RECORD) as temp:
        root = Path(temp)
        env = {
            "HOME": temp, "PATH": os.environ["PATH"], "GIT_CEILING_DIRECTORIES": str(RECORD),
            "PYTHONDONTWRITEBYTECODE": "1", "M5DOC_TLS_ENABLED": "false",
        }

        def run(*args):
            return subprocess.run(args, cwd=root, env=env, capture_output=True, text=True, check=True)

        with tarfile.open(fileobj=io.BytesIO(archive)) as snapshot:
            snapshot.extractall(path=root, filter="data")
        run("git", "apply", "--check", PATCH)
        for name in ("baseline", "candidate"):
            fixed = name == "candidate"
            if fixed:
                run("git", "apply", PATCH)
            config = json.loads((root / "config.example.json").read_text())
            config["cloud_logging"]["enabled"] = False
            config["volcengine"]["knowledge_base_domain"] = HOST + ":1"
            config["openai_compatible"]["base_url"] = f"http://{HOST}:1"
            (root / "config.json").write_text(json.dumps(config))
            run(sys.executable, "-m", "py_compile", *MODULES)
            tests = run(sys.executable, "-m", "unittest", "discover", "-s", "tests", "-v")
            count = int(re.search(r"Ran (\d+) tests", tests.stderr).group(1))
            result = json.loads(run(sys.executable, "-B", __file__, "--child").stdout)
            result["unittest_passed"] = count
            result["compiled_modules"] = len(MODULES)
            main, extra = result["comparison"], result["additional"]
            assert count == (32 if fixed else 25)
            assert main["expected_row_ranks"] == ([1] * 6 if fixed else [4, 4, 4, 3, 5, 6])
            assert main["controls_unchanged"] == 8
            assert main["identifiers_unchanged"] == (4 if fixed else 0)
            assert main["pdf_copies"] == (1 if fixed else 2)
            for field in ["empty_notice", "failure_is_error", "document_warning", "pdf_warning"]:
                assert extra[field] is fixed, field
            results[name] = result
        results["candidate_sha256"] = {
            p: hashlib.sha256((root / p).read_bytes()).hexdigest()
            for p in ["README.md", "config.example.json", "rag.py", "server.py",
                      "tests/test_search_evidence.py"]
        }
    results["completed_utc"] = datetime.now(timezone.utc).isoformat()
    return results


if __name__ == "__main__":
    if not __debug__ or len(sys.argv) != 2:
        raise SystemExit("Run Python without optimization and pass the source repository directory.")
    report = serve() if sys.argv[1] == "--child" else replay(sys.argv[1])
    print(json.dumps(report, ensure_ascii=False, indent=2))
