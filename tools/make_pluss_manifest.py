#!/usr/bin/env python3
"""Write PlussII's own pluss.toml from a configured CMake build of this repository.

    python3 tools/make_pluss_manifest.py [build_cpp_env]

The source lists, include folders, definitions and flags of the libraries are taken from the build's compile_commands.json,
and each test program's libraries from its link line, so the manifest says what CMake does instead of a retyping of it.
Run it again after files are added or flags change, then build with:

    PLUSS_DEPS=/path/to/the/native/dependencies pluss build
"""
import json
import os
import re
import shlex
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUILD = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "build_cpp_env"))

LIBRARIES = ["plussqit_codem", "plussqit_coden", "plussqit_codeh", "pluss", "PlussTilsCore", "PlussTilsView", "PlussBI", "PlussPl", "PlussMic"]
# What each library needs from the others (headers and, for programs, link order).
LIBRARY_DEPS = {
    "plussqit_codem": [], "plussqit_coden": [], "plussqit_codeh": ["plussqit_codem", "plussqit_coden"],
    "pluss": ["plussqit_codeh", "plussqit_codem", "plussqit_coden"], "PlussTilsCore": [], "PlussTilsView": [], "PlussBI": [],
    "PlussPl": ["pluss"], "PlussMic": ["PlussPl", "PlussTilsCore", "PlussTilsView", "PlussBI", "pluss"],
}
TESTS = ["plusstils_parallel_tests", "plussmic_kindle_catalog_tests", "plussmic_table_csv_tests", "lymph_metrics_test"]


def dependency_folder(commands):
    for command in commands:
        found = re.search(r"-isystem (\S+)/include\b", command["command"])
        if found:
            return found.group(1)
    return ""


def relative(path, deps):
    path = os.path.normpath(path)
    for start, stand_in in ((os.path.join(BUILD, "generated"), "${gen}"), (deps, "${env:PLUSS_DEPS}"), (ROOT, "")):
        if start and (path == start or path.startswith(start + os.sep)):
            rest = path[len(start):].lstrip(os.sep)
            return os.path.join(stand_in, rest) if stand_in and rest else (stand_in or rest or ".")
    return path


def toml_list(items, indent="  "):
    if not items:
        return "[]"
    if sum(len(i) for i in items) < 90:
        return "[" + ", ".join(json.dumps(i) for i in items) + "]"
    return "[\n" + "".join("%s%s,\n" % (indent, json.dumps(i)) for i in items) + "]"


def parse(command):
    """(includes, defines, flags, standard, objc flags) of one compile command."""
    words = shlex.split(command)[1:]
    includes, defines, flags, objc, standard = [], [], [], [], ""
    i = 0
    while i < len(words):
        word = words[i]
        if word in ("-o", "-c", "-isysroot", "-arch", "-x"):
            i += 2
            continue
        if word == "-isystem":
            i += 2
            continue
        if word.startswith("-I"):
            includes.append(word[2:])
        elif word.startswith("-D"):
            # A definition holding a path inside the repository must not carry this machine's folder into the manifest.
            defines.append(word[2:].replace(ROOT, "${project}"))
        elif word.startswith("-std="):
            standard = word[5:]
        elif word == "-fobjc-arc":
            objc.append(word)
        elif word == "-gline-tables-only" or not word.startswith(("-ffile-prefix-map", "-O", "-DNDEBUG", "-fPIC", "-W", "-g")):
            flags.append(word)
        i += 1
    return includes, defines, flags, standard, objc


def main():
    commands = json.load(open(os.path.join(BUILD, "compile_commands.json")))
    deps = dependency_folder(commands)
    by_target = {}
    for command in commands:
        found = re.search(r"CMakeFiles/([^/]+)\.dir/", command["command"])
        if found:
            by_target.setdefault(found.group(1), []).append(command)

    out = ["# Written by tools/make_pluss_manifest.py from a configured CMake build; change that script, not this file.",
           "# PLUSS_DEPS names the folder holding the native dependencies (include/ and lib/): Arrow, Parquet, curl, libzip, SQLite.",
           "", '[project]', 'name = "PlussII"', "",
           "[all]", 'include = ["${env:PLUSS_DEPS}/include"]', ""]

    # Code generation, as PlussQit's and PlussTils' CMake files run it.
    codegen = "PlussQit/tools/codegen/"
    native = "PlussQit/src/CodeM/native/"
    generators = {
        "codeh_methods": (["python3", "PlussQit/tools/codegen/gen_codeh_methods.py", "--timeline-dt-fields", codegen + "codeh_timeline_dt_fields.tsv",
                           "--timeline-predicates", codegen + "codeh_timeline_predicates.tsv", "--timeline-strftime", codegen + "codeh_timeline_strftime.tsv",
                           "--out-dir", "${gen}/CodeH/generated"],
                          [codegen + "gen_codeh_methods.py", codegen + "codeh_timeline_dt_fields.tsv", codegen + "codeh_timeline_predicates.tsv",
                           codegen + "codeh_timeline_strftime.tsv"],
                          sorted("CodeH/generated/" + n for n in os.listdir(os.path.join(BUILD, "generated", "CodeH", "generated")))),
        "coden_fallbacks": (["python3", codegen + "gen_coden_decl_dispatch_fallbacks.py", "--note-decls", "PlussQit/src/CodeN/generated/NoteMethodDeclsGen.h",
                             "--out", "${gen}/CodeN/generated/DispatchDeclFallbacks.inc"],
                            [codegen + "gen_coden_decl_dispatch_fallbacks.py", "PlussQit/src/CodeN/generated/NoteMethodDeclsGen.h"],
                            ["CodeN/generated/DispatchDeclFallbacks.inc"]),
        "autodiff": (["python3", codegen + "generate_series_autodiff_gen.py", "--spec", native + "derivatives.yaml",
                      "--out-reverse", "${gen}/CodeM/generated/SeriesAutodiffUnaryReverseGen.h",
                      "--out-binary-reverse", "${gen}/CodeM/generated/SeriesAutodiffBinaryReverseGen.h",
                      "--out-diff", "${gen}/CodeM/generated/SeriesAutodiffDiffUnaryGen.inc"],
                     [codegen + "generate_series_autodiff_gen.py", native + "derivatives.yaml"],
                     ["CodeM/generated/SeriesAutodiffUnaryReverseGen.h", "CodeM/generated/SeriesAutodiffBinaryReverseGen.h",
                      "CodeM/generated/SeriesAutodiffDiffUnaryGen.inc"]),
        "series_wrappers": (["python3", codegen + "generate_series_methods_from_opsinternal.py", "--opsinternal", "PlussQit/src/CodeM/core/OpsInternal.h",
                             "--series-header", "PlussQit/src/CodeM/core/Series.h", "--out-decls", "${gen}/CodeM/Series/SeriesOpsInternalMethods.inc",
                             "--out-defs", "${gen}/CodeM/Series/SeriesOpsInternalMethods.cpp.inc"],
                            [codegen + "generate_series_methods_from_opsinternal.py", "PlussQit/src/CodeM/core/OpsInternal.h", "PlussQit/src/CodeM/core/Series.h"],
                            ["CodeM/Series/SeriesOpsInternalMethods.inc", "CodeM/Series/SeriesOpsInternalMethods.cpp.inc"]),
        "series_methods": (["python3", codegen + "generate_series_methods_gen_h.py", "--yaml", native + "native_functions.yaml",
                            "--opsinternal", "PlussQit/src/CodeM/core/OpsInternal.h", "--seed-list", codegen + "series_methods_seed.txt",
                            "--typed-yaml", codegen + "series_methods_typed.yaml", "--out", "${gen}/CodeM/generated/SeriesMethodsGen.h"],
                           [codegen + "generate_series_methods_gen_h.py", native + "native_functions.yaml", "PlussQit/src/CodeM/core/OpsInternal.h",
                            codegen + "series_methods_seed.txt", codegen + "series_methods_typed.yaml"],
                           ["CodeM/generated/SeriesMethodsGen.h"]),
        "ops_headers": (["python3", "PlussQit/tools/gen_ops.py", "--in", native + "native_functions.yaml", "--out", "${gen}"],
                        ["PlussQit/tools/gen_ops.py", native + "native_functions.yaml"],
                        sorted("CodeM/ops/" + n for n in os.listdir(os.path.join(BUILD, "generated", "CodeM", "ops")))
                        if os.path.isdir(os.path.join(BUILD, "generated", "CodeM", "ops")) else ["CodeM/ops/add_ops.h"]),
        "doc_index": (["python3", "PlussTils/tools/gen_doc_index.py", "${project}", "${gen}/pluss/tils/doc_index.inc"],
                      ["PlussTils/tools/gen_doc_index.py"], ["pluss/tils/doc_index.inc"]),
    }
    frontend = "PlussTils/src/PlussBI/frontend/"
    assets = [frontend + "static/css/dashboard.css", frontend + "js/dashboard.js", frontend + "html/dashboard_shell.html"]
    generators["bi_assets"] = (["python3", "tools/gen_dashboard_assets.py"] + assets + ["${gen}/pluss/bi/dashboard_assets.h"],
                               ["tools/gen_dashboard_assets.py"] + assets, ["pluss/bi/dashboard_assets.h"])
    for name, (command, inputs, outputs) in generators.items():
        out += ["[generate.%s]" % name, "command = " + toml_list(command), "inputs = " + toml_list(inputs), "outputs = " + toml_list(outputs), ""]
    version = open(os.path.join(BUILD, "generated", "pluss", "version.h")).read()
    template = open(os.path.join(ROOT, "cmake", "version.h.in")).read()
    values = {}
    for name in re.findall(r"@([A-Za-z_]+)@", template):
        before = template.split("@%s@" % name)[0].rsplit("\n", 1)[-1]
        found = re.search("^" + re.escape(re.sub(r"@[A-Za-z_]+@", "", before)) + r'([^"\n]*)', version, re.M)
        values[name] = found.group(1) if found else ""
    out += ["[generate.version]", 'template = "cmake/version.h.in"', 'output = "pluss/version.h"',
            "values = { " + ", ".join("%s = %s" % (k, json.dumps(v)) for k, v in values.items()) + " }", ""]

    for library in LIBRARIES:
        rows = by_target.get(library, [])
        if not rows:
            raise SystemExit("no compile commands for " + library)
        sources, includes, defines, flags, standard, objc = [], [], [], [], "", []
        for row in rows:
            sources.append(relative(row["file"], deps))
            i, d, f, s, o = parse(row["command"])
            includes += [x for x in (relative(v, deps) for v in i) if x not in includes]
            defines += [x for x in d if x not in defines]
            flags += [x for x in f if x not in flags]
            objc += [x for x in o if x not in objc]
            if not row["file"].endswith(".mm"):
                standard = s
        out += ["[target.%s]" % library, 'type = "static"', "standard = " + json.dumps(standard or "c++20"),
                "sources = " + toml_list(sorted(sources)), "include = " + toml_list(includes), "define = " + toml_list(defines)]
        if flags:
            out.append("flags = " + toml_list(flags))
        if objc:
            out.append("objcxx-flags = " + toml_list(objc))
        out += ["deps = " + toml_list(LIBRARY_DEPS[library]), ""]

    # Test programs: what each links besides this repository's own libraries is one external dependency each.
    for test in TESTS:
        rows = by_target.get(test, [])
        link_file = None
        for folder, _, files in os.walk(BUILD):
            if folder.endswith(test + ".dir") and "link.txt" in files:
                link_file = os.path.join(folder, "link.txt")
        if not rows or not link_file:
            continue
        words = shlex.split(open(link_file).read())[1:]
        used, link, i = [], [], 0
        while i < len(words):
            word = words[i]
            name = re.match(r"^(?:.*/)?lib(\w+)\.a$", word)
            if word in ("-o", "-isysroot", "-arch"):
                i += 2
                continue
            if name and name.group(1) in LIBRARIES:
                used.append(name.group(1))
            elif word == "-framework":
                link += ["-framework", words[i + 1]]
                i += 1
            elif word.endswith((".dylib", ".tbd", ".a")) and os.path.isabs(word):
                link.append(relative(word, deps) if word.startswith(deps) else word)
            elif word.startswith("-l"):
                link.append(word)
            elif word.startswith("-Wl,-rpath,"):
                folder = word.split(",", 2)[2]
                if folder.startswith(deps):
                    link.append("-Wl,-rpath," + relative(folder, deps))
            i += 1
        sources, includes, defines = [], [], []
        for row in rows:
            sources.append(relative(row["file"], deps))
            inc, d, _, standard, _ = parse(row["command"])
            includes += [x for x in (relative(v, deps) for v in inc) if x not in includes]
            defines += [x for x in d if x not in defines]
        out += ["[dependency.%s_links]" % test, "link = " + toml_list(link), "",
                "[target.%s]" % test, 'type = "test"', "sources = " + toml_list(sources), "include = " + toml_list(includes),
                "define = " + toml_list(defines), "deps = " + toml_list(used + [test + "_links"]), 'pch = "none"', ""]

    open(os.path.join(ROOT, "pluss.toml"), "w").write("\n".join(out))
    print("wrote pluss.toml: %d libraries, %d sources; PLUSS_DEPS=%s" % (len(LIBRARIES), sum(len(by_target[t]) for t in LIBRARIES), deps))


if __name__ == "__main__":
    main()
