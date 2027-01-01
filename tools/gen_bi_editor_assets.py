#!/usr/bin/env python3
"""Embed editable PlussBI frontend files for the native Pluss build."""
from pathlib import Path
import base64
import sys

root = Path(__file__).resolve().parent.parent
output = Path(sys.argv[1])
files = {
    "html": root / "PlussTils/src/PlussBI/frontend/html/editor.html",
    "css": root / "PlussTils/src/PlussBI/frontend/static/css/editor.css",
    "js": root / "PlussTils/src/PlussBI/frontend/js/editor.js",
}
output.parent.mkdir(parents=True, exist_ok=True)
parts = ["#pragma once", "namespace pluss::bi::editor_assets {"]
for name, path in files.items():
    content = path.read_text(encoding="utf-8")
    if name == "js":
        content = "\n".join(path.with_name(name).read_text(encoding="utf-8") for name in ("services.js", "controls.js", "tiles.js")) + "\n" + content
    parts.append(f'inline constexpr const char* {name} = R"PBI_{name.upper()}({content})PBI_{name.upper()}";')
# The canvas of a shared page: the editor's own code for drawing a page, its style sheet (a shadow root has a host, not a root) and the
# icons the canvas uses, so a shared page draws what the editor draws.
frontend = root / "PlussTils/src/PlussBI/frontend"
viewer_js = "\n".join((frontend / "js" / name).read_text(encoding="utf-8") for name in ("services.js", "controls.js", "tiles.js", "viewer.js"))
viewer_css = files["css"].read_text(encoding="utf-8").replace(":root", ":host")
html = files["html"].read_text(encoding="utf-8")
start = html.index('<svg class="icon-library"') if '<svg class="icon-library"' in html else html.index('class="icon-library"')
start = html.rfind("<", 0, start + 1) if html[start] != "<" else start
end = html.index("</svg>", start) + len("</svg>")
viewer_icons = html[start:end]
parts.append(f'inline constexpr const char* viewer_js = R"PBI_VJS({viewer_js})PBI_VJS";')
parts.append(f'inline constexpr const char* viewer_css = R"PBI_VCSS({viewer_css})PBI_VCSS";')
parts.append(f'inline constexpr const char* viewer_icons = R"PBI_VICONS({viewer_icons})PBI_VICONS";')
# The plot engine of a shared page: the loader, and the module (gzip, base64) in pieces so no source line is enormous.
wasm_folder = root / "PlussTils/src/PlussBI/wasm"
engine_js = (wasm_folder / "plot_engine.js").read_text(encoding="utf-8")
engine_wasm = base64.b64encode((wasm_folder / "plot_engine.wasm.gz").read_bytes()).decode("ascii")
parts.append(f'inline constexpr const char* engine_js = R"PBI_ENGINE({engine_js})PBI_ENGINE";')
pieces = [engine_wasm[i:i + 12000] for i in range(0, len(engine_wasm), 12000)]
parts.append("inline constexpr const char* engine_wasm =\n" + "\n".join(f'  "{piece}"' for piece in pieces) + ";")
parts.append("}")
with open(output, "w", encoding="utf-8", newline="\n") as header:
    header.write("\n".join(parts) + "\n")
