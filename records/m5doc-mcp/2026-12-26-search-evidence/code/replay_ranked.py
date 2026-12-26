"""Independent follow-up for the upstream version with JEV and bounded pages."""
import io
import json
import hashlib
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
from dataclasses import replace
from datetime import datetime, timezone
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from importlib.metadata import version
from pathlib import Path

from replay import CONTROLS, EXACT, HOST, IDENTIFIERS, LINK, MODULES, RECORD, ROWS, TOOLS

BASE = "8af2853ae112a4228f5b5efea6d81fe59da13188"
PATCH = RECORD / "patches/0002-preserve-ranking-and-source-status.patch"
PATCH_SHA = "f60b86584ebcb113e5b89ec2d2e94553d22df2ce28654808e5dff6397faace25"
SOURCES = [*MODULES, "jev_ranker.py"]
PAGE_LIMIT = 640
LARGE = [row + "\n" + str(i) * 135 for i, row in enumerate(ROWS[:4])]
CHIP = "chip data " + ("芯" * 165)


class Provider(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def do_POST(self):
        body = json.loads(self.rfile.read(int(self.headers["Content-Length"])))
        if self.path == "/v1/systemone":
            questions = body["questions"]
            assert list(questions) == ["best_evidence"]
            choice = questions["best_evidence"]
            assert choice["type"] == "choice"
            criteria = choice["criteria"]
            self.server.ranks.append([x["text"] for x in criteria.values()])
            query = body["state"]["query"]
            if "rankfail" in query:
                packet = {"answers": {}}
            else:
                if "page" in query:
                    assert self.server.ranks[-1] == [LARGE[0], LARGE[1], CHIP, LARGE[2], LARGE[3]]
                    order = [3, 2, 4]
                else:
                    order = [0, 1, 2]
                probs = {f"s{i}": p for i, p in zip(order, (0.6, 0.3, 0.1))}
                packet = {"answers": {"best_evidence": {"probabilities": probs}}}
        else:
            assert self.path == "/api/knowledge/collection/search_knowledge"
            assert body["limit"] == 10 and body["post_processing"]["rerank_switch"] is False
            query = body["query"]
            assert query == body["pre_processing"]["messages"][-1]["content"]
            filters = body.get("query_param", {}).get("doc_filter", {}).get("conds", [])
            self.server.calls.append((query, filters))
            pdf = filters == [4]
            unavailable = ("docfail" in query and not pdf) or ("pdffail" in query and pdf)
            if "empty" in query:
                rows = []
            elif "repeat" in query:
                rows = [ROWS[0], ROWS[0], ROWS[2], ROWS[3]]
            elif "page" in query:
                rows = [CHIP] if pdf else LARGE
            else:
                rows = ["PDF", "PDF"] if pdf else ROWS
            points = [{"content": t, "doc_info": {"doc_name": "ic.pdf" if pdf else "products"}} for t in rows]
            packet = {"code": 27} if unavailable else {"code": 0, "data": {"result_list": points}}
        payload = json.dumps(packet).encode()
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(payload)))
        self.end_headers()
        self.wfile.write(payload)


def exercise(client, url, provider):
    import server
    from jev_ranker import JevRanker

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

    page_counts = []
    def search(query, **options):
        offset = 0
        chunks = []
        while True:
            before = len(provider.ranks)
            result = rpc("tools/call", {
                "name": TOOLS[0],
                "arguments": {"query": query, "offset": offset, **options},
            })
            assert 0 <= len(provider.ranks) - before <= 1
            text = result["content"][0]["text"]
            page = result["structuredContent"]
            assert page["text"] == text and len(text) <= PAGE_LIMIT
            if result.get("isError"):
                return None
            assert page["outcome"] == "success" and page["offset"] == offset
            chunks.append(text[:page["returned_chars"]])
            offset += page["returned_chars"]
            if not page["has_more"]:
                assert offset == page["total_chars"] and page["next_offset"] is None
                break
            assert page["returned_chars"] and page["next_offset"] == offset
            assert len(chunks) < 10
        page_counts.append(len(chunks))
        if "page" in query:
            assert len(chunks) >= 2
            for block in (LARGE[2], CHIP, LARGE[3]):
                assert sum(chunk.count(block) for chunk in chunks) == 1
        return "".join(chunks)

    assert client.get(url + "/health", timeout=3).json()["status"] == "ok"
    names = [t["name"] for t in rpc("tools/list", {})["tools"]]
    assert names == TOOLS and not server.jev_ranker.configured
    calls = provider.calls
    def lexical(query):
        text = search(query)
        assert all(text.count(row) == 1 for row in ROWS)
        return [i for _, i in sorted((text.index(r), i) for i, r in enumerate(ROWS))]

    ranks = [lexical(q).index(i) + 1 for q, i in EXACT]
    controls = [lexical(q) for q in CONTROLS]
    kept = []
    for q in IDENTIFIERS:
        lexical(q)
        kept.append(calls[-1][0] == q)
    info = search("M5Stack DemoS3", is_chip=True, filter_type="product")
    assert ("M5Stack DemoS3", [4]) in calls[-2:] and ("DemoS3", [0, 1, 2]) in calls[-2:]
    assert len(calls) == 20 and sum(page_counts) == 19 and not provider.ranks
    main = {
        "health": "ok", "tools": names, "tool_calls": sum(page_counts),
        "provider_requests": len(calls), "target_ranks": ranks, "top_one": ranks.count(1),
        "control_row_indices": controls, "identifiers_preserved": sum(kept),
        "pdf_copies": info.count("PDF"),
    }
    empty_en = search("empty")
    empty_zh = search("empty 资料")
    failed = search("docfail")
    pdf_only = search("docfail 主控", is_chip=True)
    docs_only = search("pdffail", is_chip=True)
    assert "PDF" in pdf_only and ROWS[0] in docs_only
    extra = {
        "empty_en": "No documentation excerpts" in empty_en, "empty_zh": "未匹配" in empty_zh,
        "failure_is_error": failed is None, "surviving_source_retained": 2,
        "document_warning": "主知识库暂不可用" in pdf_only,
        "pdf_warning": "Chip datasheets unavailable" in docs_only,
    }

    # The template deliberately leaves live ranking disabled. Exercise the real
    # request builder, HTTP adapter and parser exclusively against our fixture.
    class FixtureRanker(JevRanker):
        configured = True

    server.jev_ranker = FixtureRanker(replace(
        server.jev_config, api_url=f"http://{HOST}:{provider.server_port}/v1/systemone"
    ))
    # Leave time for the default request bucket to refill before the next group.
    time.sleep(3)
    before = len(page_counts)
    pages = []
    for query, label in (("page DemoS3", "[Chip datasheet: ic.pdf]"),
                         ("page DemoS3 引脚", "【芯片文档：ic.pdf】")):
        text = search(query, is_chip=True)
        assert label in text and text.index(LARGE[2]) < text.index(CHIP) < text.index(LARGE[3])
        assert LARGE[0] not in text and LARGE[1] not in text
        pages.append(page_counts[-1])
    repeated = search("repeat DemoS3")
    candidates = len(provider.ranks[-1])
    fallback = search("rankfail DemoS3")
    assert len(provider.ranks) == sum(page_counts[before:])
    return {
        "lexical": main, "availability": extra,
        "jev_fixture": {
            "english_and_chinese_page_counts": pages,
            "calls_including_continuations": sum(page_counts[before:]),
            "choice_posts": len(provider.ranks), "selected_order": [3, 2, 4],
            "criteria_on_duplicate_input": candidates,
            "distinct_in_top_three": sum(row in repeated for row in ROWS),
            "lexical_fallback_target_first": fallback.index(ROWS[3]) < fallback.index(ROWS[0]),
        },
    }


def serve():
    assert Path.cwd().parent == RECORD
    os.environ["M5DOC_SEARCH_OUTPUT_MAX_CHARS"] = str(PAGE_LIMIT)
    import requests
    import uvicorn
    sys.path.insert(0, os.getcwd())
    import rag
    import server

    assert not server.cloud_logger.config.enabled
    assert rag.g_knowledge_base_domain.startswith(HOST + ":")
    with ThreadingHTTPServer((HOST, 0), Provider) as provider, socket.socket() as sock:
        provider.calls, provider.ranks = [], []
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
                return exercise(client, url, provider)
        finally:
            app.should_exit = True
            api.join(timeout=4)
            provider.shutdown()
            stub.join(timeout=3)
            assert not api.is_alive() and not stub.is_alive()


def replay(repo):
    assert hashlib.sha256(PATCH.read_bytes()).hexdigest() == PATCH_SHA
    archive = subprocess.check_output([
        "git", "-C", repo, "archive", BASE, *SOURCES, "tests", "README.md", "config.example.json",
    ])
    results = {
        "source": "ranked search with synthetic provider and loopback probability responses",
        "started_utc": datetime.now(timezone.utc).isoformat(),
        "base": BASE, "patch_sha256": PATCH_SHA, "page_limit": PAGE_LIMIT,
        "runtime": [platform.system(), platform.machine(), platform.python_version()],
        "packages": {name: version(name) for name in ["mcp", "volcengine", "requests", "uvicorn"]},
    }
    with tempfile.TemporaryDirectory(dir=RECORD) as temp:
        root = Path(temp)
        env = {
            "HOME": temp, "PATH": os.environ["PATH"], "GIT_CEILING_DIRECTORIES": str(RECORD),
            "PYTHONDONTWRITEBYTECODE": "1", "M5DOC_TLS_ENABLED": "false",
            "M5DOC_JEV_ENABLED": "false",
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
            run(sys.executable, "-m", "py_compile", *SOURCES)
            tests = run(sys.executable, "-m", "unittest", "discover", "-s", "tests", "-v")
            count = int(re.search(r"Ran (\d+) tests", tests.stderr).group(1))
            result = json.loads(run(sys.executable, "-B", __file__, "--child").stdout)
            result["unittest_passed"] = count
            result["compiled_modules"] = len(SOURCES)
            main, extra, ranked = result["lexical"], result["availability"], result["jev_fixture"]
            assert count == (53 if fixed else 46)
            assert main["identifiers_preserved"] == (4 if fixed else 0)
            assert main["pdf_copies"] == (1 if fixed else 2)
            assert extra["empty_en"]
            for field in ["empty_zh", "failure_is_error", "document_warning", "pdf_warning"]:
                assert extra[field] is fixed, field
            assert ranked["criteria_on_duplicate_input"] == (3 if fixed else 4)
            assert ranked["distinct_in_top_three"] == (3 if fixed else 2)
            assert ranked["lexical_fallback_target_first"] is fixed
            if fixed:
                assert main["top_one"] == 6
                assert main["control_row_indices"] == results["baseline"]["lexical"]["control_row_indices"]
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
