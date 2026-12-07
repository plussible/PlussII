#!/usr/bin/env python3
"""Embed PlussBI's front-end files in pluss/bi/dashboard_assets.h, as PlussTils/src/PlussBI/CMakeLists.txt does.

    python3 tools/gen_dashboard_assets.py dashboard.css dashboard.js dashboard_shell.html out.h
"""
import sys

css, js, html, out = sys.argv[1:5]
text = ["#pragma once", "", "// Generated from the files under PlussTils/src/PlussBI/frontend/. Edit those, not this.", "",
        "namespace pluss::bi::assets {", ""]
for name, path in (("kDashboardCss", css), ("kDashboardJs", js), ("kDashboardShellHtml", html)):
    with open(path, encoding="utf-8") as source:
        text += ['inline constexpr const char* %s = R"PLUSSBI_ASSET(%s)PLUSSBI_ASSET";' % (name, source.read()), ""]
text += ["} // namespace pluss::bi::assets", ""]
with open(out, "w", encoding="utf-8") as header:
    header.write("\n".join(text))
