#!/usr/bin/env python3
"""Write PlussII's own pluss.toml from what configured CMake builds of this repository say, on each system.

    python3 tools/make_pluss_manifest.py [build_cpp_env]              this system's build, then write pluss.toml
    python3 tools/make_pluss_manifest.py --collect BUILD --deps DIR   only record this system's build

The source lists, include folders, definitions and flags of the libraries are taken from a build's compile_commands.json,
and each test program's libraries from its link line, so the manifest says what CMake does instead of a retyping of it.
Each system's facts are kept in tools/pluss_manifest/<system>.json (the "pluss manifest collect" workflow makes the Linux
and Windows ones); pluss.toml is the three merged. Run it again after files are added or flags change, then build with:

    PLUSS_DEPS=/path/to/the/native/dependencies pluss build

--tracked leaves out files git does not know yet.
"""
import json
import os
import re
import shlex
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))).replace("\\", "/")
RECORDS = ROOT + "/tools/pluss_manifest"
PLATFORM = "windows" if os.name == "nt" else "macos" if sys.platform == "darwin" else "linux"
ORDER = ["macos", "linux", "windows"]

LIBRARIES = ["plussqit_codem", "plussqit_coden", "plussqit_codeh", "pluss", "PlussTilsCore", "PlussTilsView", "PlussBI", "PlussPl", "PlussMic"]
# What each library needs from the others (headers and, for programs, link order).
LIBRARY_DEPS = {
    "plussqit_codem": [], "plussqit_coden": [], "plussqit_codeh": ["plussqit_codem", "plussqit_coden"],
    "pluss": ["plussqit_codeh", "plussqit_codem", "plussqit_coden"], "PlussTilsCore": [], "PlussTilsView": [], "PlussBI": [],
    "PlussPl": ["pluss"], "PlussMic": ["PlussPl", "PlussTilsCore", "PlussTilsView", "PlussBI", "pluss"],
}
TESTS = ["plusstils_parallel_tests", "plussmic_kindle_catalog_tests", "plussmic_table_csv_tests", "lymph_metrics_test"]


def slashes(path):
    return os.path.normpath(path).replace("\\", "/")


def inside(path, start):
    if os.name == "nt":
        path, start = path.lower(), start.lower()
    return path == start or path.startswith(start + "/")


def dependency_folder(commands):
    for command in commands:
        found = re.search(r"-isystem (\S+)/include\b", command["command"])
        if found:
            return found.group(1)
    return ""


def relative(path, build, deps):
    path = slashes(path)
    for start, stand_in in ((build + "/generated", "${gen}"), (deps, "${env:PLUSS_DEPS}"), (ROOT, "")):
        if start and inside(path, start):
            rest = path[len(start):].lstrip("/")
            return (stand_in + "/" + rest) if stand_in and rest else (stand_in or rest or ".")
    return path


def words_of(command):
    if os.name == "nt":  # a backslash is a folder separator, except before a quote
        command = command.replace('\\"', "\0").replace("\\", "/").replace("\0", '\\"')
    return shlex.split(command)


# What the Microsoft-style driver is given that clang++ does itself, or that only shapes warnings and output files.
CL_DROPPED = re.compile(r"^[-/](nologo|TP|TC|GR|GS|Gy|GF|Gm|FS|EH|MD|MT|O|Ob|Oi|Ot|Fo|Fd|Fp|W|w\d|wd|we|bigobj|utf-8|showIncludes|Z7|Zi|ZI|permissive|Zc:|diagnostics|external:W|c$|RTC|DEBUG)")


def parse(command, windows):
    """(includes, system includes, defines, flags, standard, objc flags) of one compile command."""
    words = words_of(command)[1:]
    includes, system, defines, flags, objc, standard = [], [], [], [], [], ""
    i = 0
    while i < len(words):
        word = words[i]
        if word in ("-o", "-c", "-isysroot", "-arch", "-x", "/c", "--"):
            i += 1 if word in ("--", "/c") else 2
            continue
        if word in ("-isystem", "-imsvc", "-external:I", "/external:I"):
            system.append(words[i + 1])
            i += 2
            continue
        option = word[1:] if windows and word.startswith(("/", "-")) else None
        if word.startswith("-I") or (windows and word.startswith("/I")):
            includes.append(word[2:])
        elif word.startswith(("-imsvc", "-external:I", "/external:I")):
            system.append(word.split("I", 1)[1] if "external" in word else word[6:])
        elif word.startswith("-D") or (windows and word.startswith("/D")):
            # A definition holding a path inside the repository must not carry this machine's folder into the manifest.
            defines.append(word[2:].replace(ROOT, "${project}"))
        elif word.startswith("-std=") or (windows and word.startswith(("-std:", "/std:"))):
            standard = word[5:]
        elif windows and word.startswith(("/clang:", "-clang:")):
            flags.append(word[7:])
        elif windows and option is not None and CL_DROPPED.match(word):
            pass
        elif windows and not word.startswith("-"):
            pass  # the source file
        elif word == "-fobjc-arc":
            objc.append(word)
        elif word == "-gline-tables-only" or not word.startswith(("-ffile-prefix-map", "-O", "-DNDEBUG", "-fPIC", "-fPIE", "-W", "-g")):
            flags.append(word)
        i += 1
    return includes, system, defines, flags, standard, objc


def unique(into, items):
    into += [x for x in items if x not in into]


def link_words(build, test):
    """The libraries on a test program's link line, from either kind of build folder."""
    for folder, _, files in os.walk(build):
        if folder.replace("\\", "/").endswith("/" + test + ".dir") and "link.txt" in files:
            return words_of(open(os.path.join(folder, "link.txt")).read())[1:]
    if not os.path.isfile(build + "/build.ninja"):
        return None
    words, mine = [], False
    for line in open(build + "/build.ninja", errors="replace"):
        if line.startswith("build "):
            mine = re.search(r": CXX_EXECUTABLE_LINKER__" + test + r"_", line) is not None
        elif mine and re.match(r"  (LINK_LIBRARIES|LINK_PATH) = ", line):
            value = line.split(" = ", 1)[1].strip().replace("$ ", "\0").replace("$:", ":").replace("$$", "$")
            words += [w.replace("\0", " ") for w in words_of(value)]
    return words or None


def library_name(word):
    found = re.match(r"^(?:.*/)?(?:lib(\w+)\.a|(\w+)\.lib)$", word)
    return (found.group(1) or found.group(2)) if found else None


def collect(build, deps):
    build = slashes(os.path.abspath(build))
    commands = json.load(open(build + "/compile_commands.json"))
    deps = slashes(deps) if deps else dependency_folder(commands)
    windows = PLATFORM == "windows"
    by_target = {}
    for command in commands:
        found = re.search(r"CMakeFiles/([^/]+)\.dir/", (command["command"] + " " + command.get("output", "")).replace("\\", "/"))
        if found:
            by_target.setdefault(found.group(1), []).append(command)

    def facts(rows):
        one = {"sources": [], "include": [], "define": [], "flags": [], "objcxx-flags": [], "standard": ""}
        for row in rows:
            unique(one["sources"], [relative(row["file"], build, deps)])
            includes, system, defines, flags, standard, objc = parse(row["command"], windows)
            unique(one["include"], [relative(v, build, deps) for v in includes])
            unique(one["include"], [x for x in (relative(v, build, deps) for v in system)
                                    if x != "${env:PLUSS_DEPS}/include" and "/SDKs/" not in x])
            unique(one["define"], defines)
            unique(one["flags"], flags)
            unique(one["objcxx-flags"], objc)
            if not row["file"].endswith(".mm"):
                one["standard"] = standard
        one["sources"].sort()
        return one

    record = {"targets": {}, "tests": {}, "known": known_sources()}
    for library in LIBRARIES:
        if library not in by_target:
            raise SystemExit("no compile commands for " + library)
        record["targets"][library] = facts(by_target[library])
    for test in TESTS:
        words = link_words(build, test)
        if test not in by_target or words is None:
            print("not in this build: " + test)
            continue
        used, link, i = [], [], 0
        while i < len(words):
            word = words[i]
            if word in ("-o", "-isysroot", "-arch"):
                i += 2
                continue
            name = library_name(word)
            if name in LIBRARIES:
                used.append(name)
            elif word == "-framework":
                link += ["-framework", words[i + 1]]
                i += 1
            elif word.endswith((".dylib", ".tbd", ".a", ".so", ".lib")) and os.path.isabs(word):
                system = re.match(r"^/usr/lib(?:/[\w-]+-linux-gnu)?/lib([\w.+-]+)\.so$", word)
                link.append("-l" + system.group(1) if system else relative(word, build, deps) if inside(slashes(word), deps) else slashes(word))
            elif word.endswith(".lib") and "/" not in word:
                link.append("-l" + word[:-4])
            elif word.startswith(("-l", "-pthread")):
                link.append(word)
            elif word.startswith("-Wl,-rpath,"):
                folder = word.split(",", 2)[2]
                if deps and inside(folder, deps):
                    link.append("-Wl,-rpath," + relative(folder, build, deps))
            elif not (word.startswith(("-O", "-D", "-Wl,-search_paths", "-Wl,-headerpad")) or word.endswith((".o", ".obj"))):
                print("link word left out of %s: %s" % (test, word))
            i += 1
        one = facts(by_target[test])
        one.update({"used": used, "link": link})
        record["tests"][test] = one

    record["generated"] = {}
    for key, folder in (("codeh", "CodeH/generated"), ("ops", "CodeM/ops")):
        path = build + "/generated/" + folder
        if os.path.isdir(path):
            record["generated"][key] = sorted(folder + "/" + n for n in os.listdir(path))
    version = open(build + "/generated/pluss/version.h").read()
    template = open(ROOT + "/cmake/version.h.in").read()
    values = {}
    for name in re.findall(r"@([A-Za-z_]+)@", template):
        before = template.split("@%s@" % name)[0].rsplit("\n", 1)[-1]
        found = re.search("^" + re.escape(re.sub(r"@[A-Za-z_]+@", "", before)) + r'([^"\n]*)', version, re.M)
        values[name] = found.group(1) if found else ""
    values.update({"CMAKE_CXX_COMPILER_ID": "${compiler-id}", "CMAKE_CXX_COMPILER_VERSION": "${compiler-version}"})
    record["version"] = values
    return record


def known_sources():
    """The repository's sources when a record was made: a file newer than a record is not thereby another system's."""
    listed = subprocess.run(["git", "-C", ROOT, "ls-files", "--cached", "--others", "--exclude-standard", "*.cpp", "*.cc", "*.c", "*.mm", "*.cu"],
                            capture_output=True, text=True, check=True).stdout.split("\n")
    return sorted(x for x in listed if x)


def split(records, pick, key):
    """(what every system has, what each has besides). `pick` gives a record's table, or None if it has no such table."""
    tables = {p: pick(r) for p, r in records.items() if pick(r) is not None}
    lists = {p: t.get(key, []) for p, t in tables.items()}

    def everywhere(item):
        for p, items in lists.items():
            if item in items:
                continue
            # A source that did not exist when this system was recorded says nothing about it.
            if key == "sources" and item not in records[p]["known"] and not item.startswith("$"):
                continue
            return False
        return True

    common = []
    for p in ORDER:
        unique(common, [x for x in lists.get(p, []) if everywhere(x)])
    return common, {p: [x for x in items if x not in common] for p, items in lists.items()}


def emit(out, header, records, pick, keys, base_lines):
    parts = {key: split(records, pick, key) for key in keys}
    out.append("[%s]" % header)
    out += base_lines
    for key in keys:
        common = parts[key][0]
        if common or key == "sources":
            out.append("%s = %s" % (key, toml_list(sorted(common) if key == "sources" else common)))
    out.append("")
    for platform in ORDER:
        lines = ["%s = %s" % (key, toml_list(parts[key][1][platform])) for key in keys if parts[key][1].get(platform)]
        if lines:
            out += ["[%s.%s]" % (header, platform)] + lines + [""]


def toml_list(items, indent="  "):
    if not items:
        return "[]"
    if sum(len(i) for i in items) < 90:
        return "[" + ", ".join(json.dumps(i) for i in items) + "]"
    return "[\n" + "".join("%s%s,\n" % (indent, json.dumps(i)) for i in items) + "]"


def main():
    arguments = sys.argv[1:]
    only_collect = "--collect" in arguments
    tracked = "--tracked" in arguments  # leave out files git does not know yet, for a manifest that is to be committed
    deps = ""
    if "--deps" in arguments:
        at = arguments.index("--deps")
        deps = arguments[at + 1]
        del arguments[at:at + 2]
    arguments = [a for a in arguments if a not in ("--collect", "--tracked")]
    build = os.path.abspath(arguments[0] if arguments else ROOT + "/build_cpp_env")
    os.makedirs(RECORDS, exist_ok=True)
    record = collect(build, deps)
    if tracked:
        listed = set(subprocess.run(["git", "-C", ROOT, "ls-files"], capture_output=True, text=True, check=True).stdout.split("\n"))
        record["known"] = [x for x in record["known"] if x in listed]
        for table in list(record["targets"].values()) + list(record["tests"].values()):
            table["sources"] = [x for x in table["sources"] if x.startswith("$") or x in listed]
    with open("%s/%s.json" % (RECORDS, PLATFORM), "w", newline="\n") as f:
        json.dump(record, f, indent=1)
        f.write("\n")
    if not only_collect:
        write()


def write():
    records = {p: json.load(open("%s/%s.json" % (RECORDS, p))) for p in ORDER if os.path.isfile("%s/%s.json" % (RECORDS, p))}

    def listed(key):
        names = []
        for p in ORDER:
            unique(names, records.get(p, {}).get("generated", {}).get(key, []))
        return sorted(names)

    out = ["# Written by tools/make_pluss_manifest.py from configured CMake builds; change that script, not this file.",
           "# PLUSS_DEPS names the folder holding the native dependencies (include/ and lib/): Arrow, Parquet, curl, libzip, SQLite.",
           "# Systems recorded: " + ", ".join(records) + ".",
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
                          listed("codeh")),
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
                        listed("ops") or ["CodeM/ops/add_ops.h"]),
        "doc_index": (["python3", "PlussTils/tools/gen_doc_index.py", "${project}", "${gen}/pluss/tils/doc_index.inc"],
                      ["PlussTils/tools/gen_doc_index.py"], ["pluss/tils/doc_index.inc"]),
    }
    frontend = "PlussTils/src/PlussBI/frontend/"
    assets = [frontend + "static/css/dashboard.css", frontend + "js/dashboard.js", frontend + "html/dashboard_shell.html"]
    generators["bi_assets"] = (["python3", "tools/gen_dashboard_assets.py"] + assets + ["${gen}/pluss/bi/dashboard_assets.h"],
                               ["tools/gen_dashboard_assets.py"] + assets, ["pluss/bi/dashboard_assets.h"])
    for name, (command, inputs, outputs) in generators.items():
        out += ["[generate.%s]" % name, "command = " + toml_list(command), "inputs = " + toml_list(inputs), "outputs = " + toml_list(outputs), ""]
    values = records.get("macos", next(iter(records.values())))["version"]
    out += ["[generate.version]", 'template = "cmake/version.h.in"', 'output = "pluss/version.h"',
            "values = { " + ", ".join("%s = %s" % (k, json.dumps(v)) for k, v in values.items()) + " }", ""]

    keys = ["sources", "include", "define", "flags", "objcxx-flags"]
    count = 0
    for library in LIBRARIES:
        pick = lambda r, name=library: r["targets"][name]
        standard = next(pick(r)["standard"] for r in records.values()) or "c++20"
        emit(out, "target." + library, records, pick, keys,
             ['type = "static"', "standard = " + json.dumps(standard), "deps = " + toml_list(LIBRARY_DEPS[library])])
        count += len(split(records, pick, "sources")[0])

    # Test programs: what each links besides this repository's own libraries is one external dependency each.
    for test in TESTS:
        pick = lambda r, name=test: r["tests"].get(name)
        if not any(pick(r) for r in records.values()):
            continue
        out += ["[dependency.%s_links]" % test, ""]
        for platform, record in records.items():
            if pick(record):  # link order matters, so each system's line is kept whole
                out += ["[dependency.%s_links.%s]" % (test, platform), "link = " + toml_list(pick(record)["link"]), ""]
        used = []
        for record in records.values():
            unique(used, (pick(record) or {}).get("used", []))
        emit(out, "target." + test, records, pick, ["sources", "include", "define"],
             ['type = "test"', "deps = " + toml_list(used + [test + "_links"]), 'pch = "none"'])

    with open(ROOT + "/pluss.toml", "w", newline="\n") as f:
        f.write("\n".join(out))
    print("wrote pluss.toml: %d libraries, %d sources everywhere; systems: %s" % (len(LIBRARIES), count, ", ".join(records)))


if __name__ == "__main__":
    main()
