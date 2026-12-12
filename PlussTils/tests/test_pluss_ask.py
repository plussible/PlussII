"""End-to-end checks for Plussist's bundled docs, refresh, and local-model path."""

from contextlib import redirect_stdout
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import importlib.util
import io
import json
import os
from pathlib import Path
import struct
import sys
import tempfile
import threading
import unittest
from unittest.mock import patch
import zlib


SCRIPT = Path(__file__).resolve().parents[1] / "tools/pluss_cli/pluss_ask.py"
sys.path.insert(0, str(SCRIPT.parent))
SPEC = importlib.util.spec_from_file_location("pluss_ask", SCRIPT)
ask = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(ask)
REVISION = "a" * 40
SOURCE = "PlussQit/docs/sphinx/api/series/sensitivity.md"
SLUG = "qit/api/series/sensitivity"


class Handler(BaseHTTPRequestHandler):
    calls = []

    def do_GET(self):
        self.calls.append(self.path)
        content = {
            "/docs-source-revision.txt": REVISION,
            "/docs-manifest.json": json.dumps([{"slug": SLUG, "source": SOURCE, "title": "Series::sensitivity"}]),
            "/docs-assistant-index.json": json.dumps({"revision": REVISION, "entries": [
                {"slug": SLUG, "terms": "series sensitivity reverse"}]}),
            f"/docs-content/{SOURCE}": "# Series::sensitivity\n\nSeries Series::sensitivity() const\n\nNew published explanation.\n",
        }.get(self.path)
        if content is None:
            self.send_error(404)
            return
        body = content.encode()
        self.send_response(200)
        self.send_header("Content-Type", "text/plain")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_POST(self):
        size = int(self.headers["Content-Length"])
        payload = json.loads(self.rfile.read(size))
        assert "New published explanation" in payload["messages"][1]["content"]
        body = json.dumps({"message": {"content": "Use Series::sensitivity()."}}).encode()
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, *_):
        pass


class AskTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        docs = self.root / "sdk/share/pluss/docs"
        docs.mkdir(parents=True)
        text = b"# Series::sensitivity\n\nOld bundled explanation.\n"
        packed = zlib.compressobj(wbits=-15)
        payload = packed.compress(text) + packed.flush()
        name = SOURCE.encode()
        offset = 12 + 2 + len(name) + 16
        (docs / "docs.pack").write_bytes(b"PLDOCPK1" + struct.pack("<I", 1) +
            struct.pack("<H", len(name)) + name + struct.pack("<QII", offset, len(payload), len(text)) + payload)
        (docs / "ask-index.json").write_text(json.dumps([{
            "slug": SLUG, "source": SOURCE, "title": "Series::sensitivity", "terms": "series sensitivity reverse"}]))
    def start_server(self):
        self.server = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
        self.thread = threading.Thread(target=self.server.serve_forever, daemon=True)
        self.thread.start()
        self.addCleanup(self.server.server_close)
        self.addCleanup(self.server.shutdown)
        Handler.calls = []
        self.site = f"http://127.0.0.1:{self.server.server_port}"

    def run_ask(self, *options):
        output = io.StringIO()
        with redirect_stdout(output):
            code = ask.main(["--prefix", str(self.root / "sdk"), *options, "Series sensitivity"])
        self.assertEqual(code, 0)
        return output.getvalue()

    def test_offline_bundle_and_refresh_cache(self):
        self.start_server()
        with patch.object(ask, "SITE", self.site), patch.object(ask, "cache_dir", return_value=self.root / "cache"):
            self.assertIn("Docs: bundled", self.run_ask("--offline"))
            row = ask.bundle_index(self.root / "sdk")[0]
            self.assertIn("Old bundled explanation", ask.page_text(row, None, self.root / "cache", self.root / "sdk", True))
            self.assertEqual(Handler.calls, [])
            self.assertIn(REVISION[:12], self.run_ask("--refresh"))
            self.assertIn("New published explanation", ask.page_text(row, REVISION, self.root / "cache", self.root / "sdk", True))
            requests = len(Handler.calls)
            self.assertIn(REVISION[:12], self.run_ask())
            self.assertEqual(len(Handler.calls), requests)

    def test_local_model_receives_selected_page(self):
        self.start_server()
        with patch.object(ask, "SITE", self.site), patch.object(ask, "cache_dir", return_value=self.root / "cache"), \
             patch.dict(os.environ, {"PLUSS_ASK_OLLAMA_URL": f"{self.site}/api/chat"}):
            output = self.run_ask("--refresh", "--provider", "ollama", "--model", "fixture")
            self.assertIn("Use Series::sensitivity().", output)
            self.assertIn("Generated code was not compiled", output)
            self.assertIn(SLUG, output)

    def test_documented_operations_compose_and_extra_intent_is_refused(self):
        root = SCRIPT.parents[3]
        knowledge = json.loads((root / "PlussTils/docs/plussist/series_knowledge.json").read_text())
        entries = [{"slug": op["slug"], "source": f"PlussQit/docs/sphinx/api/series/{op['method']}.md"}
                   for op in knowledge["operations"]]
        read_page = lambda row: (root / row["source"]).read_text()  # noqa: E731
        plan = ask.compose_series("Create a Series from [1, 4, 9], take square roots, then compute sum and mean",
                                  knowledge, entries, read_page)
        self.assertIsNotNone(plan)
        self.assertIn("input.sqrt()", plan["code"])
        self.assertIn("result.sum().item<double>()", plan["code"])
        self.assertIn("result.mean().item<double>()", plan["code"])
        self.assertEqual(plan["sources"], ["qit/api/series/sqrt", "qit/api/series/sum", "qit/api/series/mean"])
        self.assertIsNone(ask.compose_series("Plot [1, 4, 9] and compute mean", knowledge, entries, read_page))
        scalar_chain = ask.compose_series("Series [1, 4, 9] sum then square", knowledge, entries, read_page)
        self.assertIsNotNone(scalar_chain)
        self.assertIn("input.sum().square()", scalar_chain["code"])
        self.assertIsNone(ask.compose_series("Series [1, 4, 9] sum and square", knowledge, entries, read_page))
        self.assertIsNone(ask.compose_series("Series [1, 4, 9] sum then cumulative sum", knowledge, entries, read_page))
        goal_first = ask.compose_series("Find the mean of square roots of Series [1, 4, 9]", knowledge, entries, read_page)
        self.assertIsNotNone(goal_first)
        self.assertIn("input.sqrt().mean()", goal_first["code"])
        self.assertEqual(goal_first["sources"], ["qit/api/series/sqrt", "qit/api/series/mean"])
        scalar_goal = ask.compose_series("Find the square of sum of Series [1, 4, 9]", knowledge, entries, read_page)
        self.assertIsNotNone(scalar_goal)
        self.assertIn("input.sum().square()", scalar_goal["code"])
        self.assertIsNone(ask.compose_series("Find the mean of sum of Series [1, 4, 9]", knowledge, entries, read_page))
        richer = ask.compose_series("Create a Series from [1, 2, 3], take natural logarithm, then compute mean and standard deviation",
                                    knowledge, entries, read_page)
        self.assertIsNotNone(richer)
        self.assertIn("input.log()", richer["code"])
        self.assertIn("result.std().item<double>()", richer["code"])
        self.assertIn("qit/api/series/std", richer["sources"])
        for operation in knowledge["operations"]:
            with self.subTest(operation=operation["method"]):
                request = (f"Create a Series from [1, 2, 3], apply {operation['aliases'][0]}" if operation["kind"] == "transform"
                           else f"Create a Series from [1, 2, 3], compute {operation['aliases'][0]}")
                result = ask.compose_series(request, knowledge, entries, read_page)
                self.assertIsNotNone(result)
                self.assertIn(operation["slug"], result["sources"])

    def test_dataframe_workflow_is_complete_and_checked(self):
        root = SCRIPT.parents[3]
        knowledge = json.loads((root / "PlussTils/docs/plussist/dataframe_knowledge.json").read_text())
        sources = {
            "mic/api/dataframe": "PlussMic/docs/sphinx/api/dataframe",
            "mic/api/dataframe-plot": "PlussMic/docs/sphinx/api/dataframe-plot",
            "mic/api/shelf": "PlussMic/docs/sphinx/api/shelf",
            "pl/api/studio": "PlussPl/docs/sphinx/api/studio",
        }
        entries = [{"slug": check["slug"], "source": f"{sources[check['slug'].rsplit('/', 1)[0]]}/{check['slug'].rsplit('/', 1)[1]}.md"}
                   for check in knowledge["checks"]]
        read_page = lambda row: (root / row["source"]).read_text()  # noqa: E731
        request = ("Load monthly_sales.csv, add target as sales * 1.10, plot month against sales and target, "
                   "save chart to sales_vs_target.svg and save data to monthly_sales_with_target.csv")
        plan = ask.compose_dataframe(request, knowledge, entries, read_page)
        self.assertIsNotNone(plan)
        self.assertIn('DataFrame::load_csv("monthly_sales.csv")', plan["code"])
        self.assertIn('auto accessor = planned.plot()', plan["code"])
        self.assertIn('accessor.line("month", {"sales", "target"})', plan["code"])
        self.assertIn('planned.save_csv("monthly_sales_with_target.csv")', plan["code"])
        self.assertIsNone(ask.compose_dataframe(request + " and email me the result", knowledge, entries, read_page))
        self.assertIsNone(ask.compose_dataframe(request.replace("sales and target", "revenue and target"), knowledge, entries, read_page))
        self.assertIsNone(ask.compose_dataframe(request, knowledge, entries,
                                               lambda row: read_page(row).replace("save_svg", "removed")))

    def test_api_facts_are_coherent(self):
        body = ("# Series::sum\n\n## Signatures\n\n```cpp\nSeries Series::sum() const\n```\n\n"
                "## What It Does\n\nAdds all values in the Series.\n\n## Examples\n\n")
        self.assertEqual(ask.search_facts(body, "Series sum"),
                         ["Series Series::sum() const", "Adds all values in the Series."])

    def test_exact_symbols_and_commands_beat_incidental_mentions(self):
        entries = [
            {"slug": "ai/api/procedure/ice", "title": "pluss::ai::procedure (ice)", "terms": "ice model"},
            {"slug": "ai/api/ice/model", "title": "pluss::ai::ice::Model", "terms": "ice model"},
            {"slug": "ai/api/search/run", "title": "Search::run", "terms": "run pluss"},
            {"slug": "tils/api/cli-run", "title": "pluss run", "terms": "run pluss build"},
            {"slug": "tils/manual/tils-cli", "title": "The pluss command", "terms": "run pluss build"},
        ]
        self.assertEqual(ask.rank("pluss::ai::ice::Model", entries, 2)[0]["slug"], "ai/api/ice/model")
        self.assertEqual(ask.rank("pluss run", entries, 2)[0]["slug"], "tils/api/cli-run")
        self.assertTrue(all(row["slug"].startswith("tils/") for row in ask.rank("pluss run", entries, 5)))
        self.assertEqual(ask.suggest_symbol("DataFrame::load_cvs", [
            {"slug": "mic/api/dataframe/load_csv", "title": "DataFrame::load_csv", "terms": "csv"}])["slug"],
            "mic/api/dataframe/load_csv")
        self.assertIsNone(ask.suggest_symbol("DataFrame::load_csv", [
            {"slug": "mic/api/dataframe/load_csv", "title": "DataFrame::load_csv", "terms": "csv"}]))

    def test_unrelated_request_stays_in_scope(self):
        self.assertTrue(ask.unrelated("What is the weather tomorrow?"))
        self.assertFalse(ask.unrelated("Analyze weather data with PlussII Series"))
        self.assertFalse(ask.unrelated("Use PlussII for weather"))


if __name__ == "__main__":
    unittest.main()
