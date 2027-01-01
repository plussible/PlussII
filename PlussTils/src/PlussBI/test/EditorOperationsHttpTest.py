"""Run with python3 EditorOperationsHttpTest.py /path/to/pluss_bi_editor [--controls]."""

from html.parser import HTMLParser
from xml.etree import ElementTree
import json
import zipfile
from pathlib import Path
import subprocess
import sys
import tempfile
from urllib.error import HTTPError
from urllib.parse import quote, urlencode
from urllib.request import Request, urlopen


class OperationForms(HTMLParser):
    def __init__(self):
        super().__init__()
        self.forms = []

    def handle_starttag(self, tag, attrs):
        fields = dict(attrs)
        if tag == "form" and "data-operations" in fields:
            self.forms.append(fields)



def write_dated_workbook(path):
    """A one-sheet workbook whose column `day` holds two cells in the built-in date format (serials 45352 and 45382)."""
    sheet = ("http://schemas.openxmlformats.org/spreadsheetml/2006/main")
    cell = lambda ref, text: '<c r="%s" t="inlineStr"><is><t>%s</t></is></c>' % (ref, text)
    rows = ('<row r="1">' + cell("A1", "item") + cell("B1", "day") + '</row>'
            '<row r="2">' + cell("A2", "opening") + '<c r="B2" s="1"><v>45352</v></c></row>'
            '<row r="3">' + cell("A3", "closing") + '<c r="B3" s="1"><v>45382</v></c></row>')
    parts = {
        "[Content_Types].xml": '<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="xml" ContentType="application/xml"/><Override PartName="/xl/workbook.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.sheet.main+xml"/><Override PartName="/xl/worksheets/sheet1.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml"/><Override PartName="/xl/styles.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.styles+xml"/></Types>',
        "_rels/.rels": '<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument" Target="xl/workbook.xml"/></Relationships>',
        "xl/workbook.xml": '<workbook xmlns="%s" xmlns:r="http://schemas.openxmlformats.org/officeDocument/2006/relationships"><sheets><sheet name="Sheet1" sheetId="1" r:id="rId1"/></sheets></workbook>' % sheet,
        "xl/_rels/workbook.xml.rels": '<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/worksheet" Target="worksheets/sheet1.xml"/></Relationships>',
        "xl/styles.xml": '<styleSheet xmlns="%s"><cellXfs count="2"><xf numFmtId="0"/><xf numFmtId="14"/></cellXfs></styleSheet>' % sheet,
        "xl/worksheets/sheet1.xml": '<worksheet xmlns="%s"><sheetData>%s</sheetData></worksheet>' % (sheet, rows),
    }
    with zipfile.ZipFile(path, "w") as archive:
        for name, text in parts.items():
            archive.writestr(name, '<?xml version="1.0" encoding="UTF-8"?>' + text)

def check(url, controls=False):
    origin, token = url.split("/?token=")
    headers = {"Origin": origin, "X-PlussBI-Token": token, "X-PlussBI-Filename": "sample.csv"}

    def call(path, data=None):
        if isinstance(data, dict):
            data = urlencode(data, doseq=True).encode()
        with urlopen(Request(origin + "/api/" + path, data, headers), timeout=10) as response:
            return json.load(response)

    page = OperationForms()
    with urlopen(url, timeout=10) as response:
        page.feed(response.read().decode())
    initial = call("import", b"team,value\na,1\nb,2\na,3\na,3\n")
    operations = {op["id"]: op for op in initial["operations"]}
    assert page.forms and len(operations) == len(initial["operations"])
    for form in page.forms:
        assert any((not form["data-operations"] or form["data-operations"] == op["id"])
                   and ("data-category" not in form or form["data-category"] == op["categoryId"])
                   for op in operations.values()), form
    functions = {fn["name"]: fn for fn in call("formula/functions")}
    assert functions["MEDIAN"]["category"] == "Statistics"
    assert functions["MOVAVG"]["parameters"] == "numbers, periods"
    preview = call("formula/check", {"expression": "MEDIAN(data[value])", "measure": "true"})
    assert preview["shape"] == "scalar" and float(preview["value"]) == 2.5
    samples = call("formula/examples", {"source": "team", "example0": "A", "example1": "B", "example2": "A"})
    assert samples["rows"] == [["a"], ["b"], ["a"]]
    assert 'UPPER(["team"])' in samples["matches"]
    call("formula/column", {"name": "label", "expression": "UPPER(data[team])"})
    assert call("grid?start=0&count=1")["rows"][0][-1] == "A"
    call("undo", {})
    # Equal values in separate fields must survive the HTTP parser.
    call("operation", {"id": "replace_text", "arg0": "team", "arg1": "same", "arg2": "a", "arg3": "a"})
    assert call("grid?start=0&count=1")["rows"][0][-1] == "a"
    state = call("operation", {"id": "duplicates"})
    top = next(op for op in state["operations"] if op["id"] == "top")
    assert top["fields"][-1]["max"] == 3
    for invalid in ({"id": "top", "arg0": "value", "arg1": "4"},
                    {"id": "top", "arg0": "value", "arg2": "1"},
                    {"id": "duplicates", "arg0": "extra"},
                    {"id": "group_summary", "arg0": "value", "arg1": "value", "arg2": "mean"}):
        try:
            call("operation", invalid)
        except HTTPError as error:
            assert error.code == 400 and json.load(error)["error"]
        else:
            raise AssertionError(invalid)
        assert call("state")["steps"] == state["steps"]
    # Both the original wire format and the dedicated endpoint must still work.
    call("operation", {"id": "top", "arg": ["value", "2"]})
    assert call("grid?start=0&count=2")["totalRows"] == 2
    call("undo", {})
    summary = {"group": "team", "measure": "value", "statistic": "sum"}
    call("summarize", summary)
    expected = call("grid?start=0&count=2")
    call("undo", {})
    call("operation", {"id": "group_summary", "arg0": "team", "arg1": "value", "arg2": "sum"})
    assert call("grid?start=0&count=2") == expected
    headers["X-PlussBI-Filename"] = "sort_values.csv"
    call("import", b"key,value\na,2\nb,\nc,4\n")
    for order, nulls, keys in [("Descending", "First", ["b", "c", "a"]),
                               ("Ascending", "Last", ["a", "c", "b"])]:
        call("operation", {"id": "sort", "arg0": "value", "arg1": order, "arg2": nulls})
        assert [row[0] for row in call("grid?start=0&count=3")["rows"]] == keys
    assert len(call("report")["report"]["pages"]) == 1
    call("report", {"action": "rename", "index": "0", "name": "Overview"})
    first = call("report", {"action": "bind", "index": "0", "group": "key", "measure": "value"})
    assert "<svg" in first["summary"]["svg"]
    def background(result):
        return ElementTree.fromstring(result["summary"]["svg"]).find("{*}rect").get("fill")
    assert background(first) == "rgb(247,251,255)"
    white = call("report", {"action": "formatChart", "index": 0, "settings": json.dumps({"background": "#ffffff"})})
    assert background(white) == "rgb(255,255,255)"
    settings = {"xLabel": "Sales region", "yLabel": "Sales total", "xTickAngle": "-35",
                "yLabelAngle": "-90", "yGrid": "true", "background": "#ddeecc"}
    command = {"action": "formatChart", "index": 0, "settings": json.dumps(settings)}
    styled = call("report", command)
    svg = styled["summary"]["svg"]
    assert "Sales region" in svg and "Sales total" in svg and "rgb(221,238,204)" in svg
    assert styled["report"]["pages"][0]["settings"] == settings
    legend = {"showLegend": "true", "legendName": "Sales totals", "legendPosition": "top left",
              "legendSize": "125", "barOutline": "150", "seriesOpacity": "75"}
    annotated = call("report", {**command, "settings": json.dumps(legend)})["summary"]["svg"]
    labels = " ".join(node.text or "" for node in ElementTree.fromstring(annotated).findall(".//{*}text"))
    assert "Sales totals" in labels and 'stroke-width="1.2000"' in annotated and 'fill-opacity="0.7500"' in annotated
    grid = {"xGrid": "true", "gridColour": "#123456", "gridOpacity": "75", "gridWidth": "150",
            "minorGrid": "true", "minorColour": "#abcdef"}
    def grid_svg(divisions):
        options = {**grid, "gridDivisions": str(divisions)}
        return call("report", {**command, "settings": json.dumps(options)})["summary"]["svg"]
    sparse, dense = grid_svg(2), grid_svg(7)
    assert "rgb(18,52,86)" in sparse and "stroke-opacity=\"0.7500\"" in sparse
    assert "stroke-width=\"1.2000\"" in sparse
    assert sparse.count("rgb(171,205,239)") > 0
    assert dense.count("rgb(171,205,239)") == 6 * sparse.count("rgb(171,205,239)")
    call("report", command)
    for invalid in ({"zLabel": "Height"}, {"cameraView": "top"}, {"lightingMode": "smooth"}, {"legendPosition": "wrong"}, {"titleAlign": "outside"}, {"gridOpacity": "101"}, {"gridDivisions": "1"}, {"xTickAngle": "181"}, {"xGrid": "yes"}, {"ink": "pink"}, {"unknown": "1"}):
        try:
            call("report", {**command, "settings": json.dumps(invalid), "plot": "line"})
        except HTTPError as error:
            assert error.code == 400
        else:
            raise AssertionError("Invalid chart settings accepted")
    assert call("report")["report"] == styled["report"]
    assert call("report", {**command, "settings": "{}"})["report"] == first["report"]
    page_filter = {"action": "filterPage", "index": 0, "feature": "key", "relation": "text_eq", "value": "c"}
    filtered = call("report", page_filter)
    assert float(filtered["summary"]["total"]) == 4 and filtered["summary"]["rows"] == 1
    assert len(call("grid?start=0&count=3")["rows"]) == 3
    cleared = call("report", {"action": "filterPage", "index": 0})
    assert cleared["summary"]["total"] == first["summary"]["total"]
    for plot in first["plots"]:
        spatial = plot["id"] in {"scatter3d", "line3d", "bar3d"}
        card = plot["family"] == "KPI"
        race = plot["id"] == "race"
        table = plot["family"] == "Table"
        words = plot["family"] == "Text"   # written text reads no column
        matrix = plot["family"] == "Matrix" or plot["id"] in {"heatmap", "clustermap"}   # a third text binding
        single = plot["family"] == "Distribution" or card
        undrawn = plot["family"] in {"Matrix", "Breakdown"}   # drawn by the browser, with no axes
        assert len(plot["bindings"]) == (0 if table or words else 3 if spatial or race or matrix or plot["id"] == "bubble" else 1 if single else 2)
        assert plot["dimensions"] == (3 if spatial else 2)
        # A card has no axes, grid or series; it has its own section instead.
        assert ({"x", "y"} <= set(plot["styleSections"])) != (card or table or undrawn or words)
        assert ("kpi" in plot["styleSections"]) == card
        assert ("animation" in plot["styleSections"]) == race
        assert ("animate" in plot["styleSections"]) == (not (card or race or table or undrawn or words))
        assert ("tree" in plot["styleSections"]) == (plot["id"] == "tree") and ("influence" in plot["styleSections"]) == (plot["id"] == "influencers")
        assert ("table" in plot["styleSections"]) == table and ("matrix" in plot["styleSections"]) == (plot["family"] == "Matrix")
        assert ("labels" in plot["styleSections"]) == (plot["id"] in {"column", "horizontal", "histogram"} or plot["mark"] == "Bars" and plot["family"] == "Discrete" and plot["id"] not in {"pie", "bar3d", "race"})
        assert {"chart", "canvas"} <= set(plot["styleSections"])
        assert {"z", "camera", "lighting"}.intersection(plot["styleSections"]) == ({"z", "camera"} if spatial else set())
    assert {plot["family"] for plot in first["plots"]} == {"Discrete", "Continuous", "Mixed", "Distribution", "KPI", "Text", "Table", "Matrix", "Breakdown"}
    for plot, group in (("scatter", "key"), ("box", "value"), ("scatter3d", "value")):
        try:
            call("report", {"action": "insert", "index": "0", "group": group, "measure": "value", "plot": plot})
        except HTTPError as error:
            assert error.code == 400
        else:
            raise AssertionError("Incompatible plot fields accepted")
    assert {plot["id"] for plot in first["plots"]} >= {"column", "horizontal", "line", "area"}
    try:
        call("report", {"action": "insert", "index": "0", "group": "key", "measure": "value", "plot": "unknown"})
    except HTTPError as error:
        assert error.code == 400
    else:
        raise AssertionError("Unexpected chart type accepted")
    assert len(call("report")["report"]["pages"]) == 1
    original = first["report"]["pages"][0]["colour"]
    custom = call("report", {"action": "colour", "index": "0", "colour": "#112233"})
    assert 'fill="rgb(17,34,51)"' in custom["summary"]["svg"]
    reset = call("report", {"action": "colour", "index": "0", "colour": ""})
    assert reset["report"]["pages"][0]["colour"] == original
    assert call("report", {"action": "add", "index": "0"})["report"]["active"] == "1"
    assert call("report", {"action": "select", "index": "0"})["report"]["pages"][0]["name"] == "Overview"
    inserted = call("report", {"action": "insert", "index": "0", "group": "key", "measure": "value"})
    assert inserted["report"]["active"] == "0"
    assert len(inserted["report"]["pages"][0]["visuals"]) == 2
    assert inserted["others"]["0"]["summary"]["svg"] == first["summary"]["svg"]
    filtered = call("report", page_filter)
    assert filtered["summary"]["rows"] == filtered["others"]["0"]["summary"]["rows"] == 1
    call("report", {"action": "filterPage", "index": 0})
    styled = call("report", command)
    assert styled["report"]["pages"][0]["visuals"][0]["settings"] == {}
    def edit(action, **args):
        return call("report", {"action": action, "index": 0, **args})["report"]["pages"][0]
    assert edit("moveVisual", visual=1, to=0)["visuals"][0]["settings"] == settings
    assert edit("resizeVisual", visual=0, width=4, height=24)["visuals"][0]["width"] == "4"
    for args in (dict(width=0, height=24), dict(width=3, height=-1)):
        try:
            edit("resizeVisual", visual=0, **args)
        except HTTPError as error:
            assert error.code == 400
        else:
            raise AssertionError("Invalid plot dimensions accepted")
    assert edit("layout", columns=2, rows=2)["visuals"][1]["cell"] == "2"
    assert edit("placeVisual", visual=1, to=4)["visuals"][1]["cell"] == "4"
    assert edit("placeVisual", visual=0, to=4)["visuals"][1]["settings"] == settings
    for columns, rows in [(1, 1), (0, 2), (24, 2), (-1, 2)]:
        try:
            edit("layout", columns=columns, rows=rows)
        except HTTPError as error:
            assert error.code == 400
        else:
            raise AssertionError("Invalid layout accepted")
    assert edit("insert", group="key", measure="value", cell=3)["selected"] == "1"
    assert edit("removeVisual", visual=1)["visuals"][1]["cell"] == "4"
    assert edit("layout", columns=0, rows=0)["visuals"][1]["width"] == "4"
    edit("lock")
    assert edit("selectVisual", visual=1)["selected"] == "1"
    try:
        edit("removeVisual", visual=1)
    except HTTPError as error:
        assert error.code == 400
    else:
        raise AssertionError("Removed a locked plot")
    edit("unlock")
    assert len(edit("removeVisual", visual=0)["visuals"]) == 1
    call("report", {"action": "add", "index": 0})
    assert inserted["report"]["pages"][0]["name"] == "Overview"
    call("report", {"action": "select", "index": "1"})
    on_blank = call("report", {"action": "insert", "index": "1", "group": "key", "measure": "value"})
    assert len(on_blank["report"]["pages"]) == 3 and on_blank["report"]["active"] == "1"
    moved = call("report", {"action": "move", "index": "0", "to": "2"})
    assert moved["report"]["active"] == "2" and moved["report"]["pages"][2]["name"] == "Overview"
    try:
        call("report", {"action": "move", "index": "1", "to": "-1"})
    except HTTPError as error:
        assert error.code == 400
    else:
        raise AssertionError("Invalid page move accepted")
    assert call("report")["report"] == moved["report"]
    removed = call("report", {"action": "remove", "index": "0"})
    assert removed["report"]["active"] == "1" and removed["report"]["pages"][1]["name"] == "Overview"
    print("Verified operation forms, indexed fields, limits, rejection and legacy compatibility.")
    headers["X-PlussBI-Filename"] = "products.csv"
    call("import", b'Units,Unit Price,Discount\n2,10,0.1\n3,5,0.2\n4,6,0.5\n')
    call("report", {"action": "add", "index": 1})
    binding = {"action": "bind", "index": 2, "group": "Units", "measure": "Unit Price", "z": "Discount"}
    for kind in ("scatter3d", "line3d"):
        result = call("report", {**binding, "plot": kind})
        assert result["summary"]["shown"] == 3
        assert result["report"]["pages"][2]["z"] == "Discount"
        assert all(label in result["summary"]["svg"] for label in ("Units", "Unit Price", "Discount"))
    spatial = call("report", {"action":"formatChart", "index":2, "settings":json.dumps({"zLabel":"Depth", "cameraView":"front"})})
    assert "Depth" in spatial["summary"]["svg"]
    for invalid in ({"plot":"scatter3d", "z":""}, {"plot":"line3d", "z":"missing"}, {"plot":"scatter"}):
        try:
            call("report", {**binding, **invalid})
        except HTTPError as error:
            assert error.code == 400
        else:
            raise AssertionError("Invalid depth binding accepted")
    assert call("report")["report"] == spatial["report"]
    # A KPI card names itself, is drawn as text, and refuses axis settings and a target that is not a number.
    card = call("report", {"action": "bind", "index": 2, "group": "", "measure": "Unit Price", "plot": "kpi"})
    assert card["summary"]["card"] is True and card["summary"]["caption"] == "Sum of Unit Price"
    assert "<text" in card["summary"]["svg"] and " vs " not in card["summary"]["svg"]
    targeted = call("report", {"action": "formatChart", "index": 2, "settings": json.dumps({"kpiAggregate": "mean", "kpiTarget": "1"})})
    assert targeted["summary"]["caption"] == "Mean of Unit Price" and " vs 1" in targeted["summary"]["svg"]
    for invalid in ({"xLabel": "Axis"}, {"kpiAggregate": "mode"}):
        try:
            call("report", {"action": "formatChart", "index": 2, "settings": json.dumps(invalid)})
        except HTTPError as error:
            assert error.code == 400
        else:
            raise AssertionError("Invalid card setting accepted")
    call("report", {"action": "formatChart", "index": 2, "settings": "{}"})
    # A slicer narrows the page, offers its choices from the unfiltered table, and is refused twice.
    call("report", {**binding, "plot": "scatter", "z": "", "action": "bind", "index": 2})
    added = call("report", {"action": "slicer", "index": 2, "op": "add", "feature": "Units"})
    assert "Units" in added["slicerOptions"] and added["report"]["pages"][2]["slicers"][0]["relation"] == "range"
    narrowed = call("report", {"action": "slicer", "index": 2, "op": "set", "feature": "Units", "value": "0/0"})
    assert "error" in narrowed or narrowed["summary"]["shown"] <= 3
    for bad in ({"op": "add", "feature": "Units"}, {"op": "set", "feature": "Missing", "value": "1"}, {"op": "bogus", "feature": "Units"}):
        try:
            call("report", {"action": "slicer", "index": 2, **bad})
        except HTTPError as error:
            assert error.code == 400
        else:
            raise AssertionError("Invalid slicer command accepted")
    call("report", {"action": "slicer", "index": 2, "op": "remove", "feature": "Units"})
    flat = call("report", {**binding, "plot":"scatter", "z":""})["report"]["pages"][2]
    assert "z" not in flat and flat["settings"] == {}
    suggestions = call("formula/examples", {"source": "Units", "other": "Unit Price", "example0": "20", "example1": "", "example2": "24"})
    assert suggestions["matches"] == ['["Units"] * ["Unit Price"]']
    expression = 'LET(gross, [Units] × ["Unit Price"], gross × (1 − [Discount]))'
    preview = call("formula/check", {"expression": expression, "measure": "false"})
    assert preview["rows"] == 3 and preview["shape"] == "column"
    call("formula/column", {"name": "Revenue", "expression": expression})
    assert [float(row[-1]) for row in call("grid?start=0&count=3")["rows"]] == [18, 12, 12]
    call("undo", {})
    assert "Revenue" not in call("state")["columns"]
    call("redo", {})
    assert call("state")["steps"][-1]["value"] == expression
    # File menu: list a folder, save a copy, open it, create a new project, and refuse to overwrite.
    listing = call("files")
    assert listing["dir"] and listing["current"].endswith("sample.pbw"), listing
    copy = str(Path(listing["dir"]) / "copy.pbw")
    call("save", b"{}")
    call("file?action=saveas&path=" + quote(copy), b"{}")
    assert any(e["name"] == "copy.pbw" and e["file"] == "true" for e in call("files")["entries"])
    assert call("files")["current"] == copy
    for action, path in (("saveas", copy), ("new", copy), ("open", str(Path(listing["dir"]) / "missing.pbw")),
                         ("open", "relative.pbw"), ("bogus", copy)):
        try:
            call("file?action=" + action + "&path=" + quote(path), b"{}")
            raise AssertionError(action)
        except HTTPError as error:
            assert error.code == 400, action
    fresh = str(Path(listing["dir"]) / "fresh.pbw")
    call("file?action=new&path=" + quote(fresh), b"{}")
    assert call("files")["current"] == fresh
    call("file?action=open&path=" + quote(copy), b"{}")
    assert call("files")["current"] == copy
    # A table can be read from disk by path, and the limit the user sets in Settings applies to it.
    with tempfile.TemporaryDirectory() as folder:
        table = Path(folder) / "ledger.csv"
        table.write_text("id,amount\n1,10\n2,20\n")
        state = call("import?path=" + quote(str(table)), b"")
        assert "ledger" in [entry["name"] for entry in state["tables"]]
        assert state["limits"]["maxImportBytes"] > 0 and state["limits"]["memoryBytes"] > 0
        table.rename(Path(folder) / "ledger2.csv")
        table = Path(folder) / "ledger2.csv"
        headers["X-PlussBI-Import-Limit"] = "8"
        try:
            call("import?path=" + quote(str(table)), b"")
            raise AssertionError("a file over the user's limit must be refused")
        except HTTPError as error:
            assert error.code == 400 and b"import limit" in error.read()
        del headers["X-PlussBI-Import-Limit"]
        listed = call("files?kind=data&dir=" + quote(folder))
        assert [entry["name"] for entry in listed["entries"]] == ["ledger2.csv"] and int(listed["entries"][0]["size"]) > 0
        for refused in (Path(folder) / "notes.txt", Path("relative.csv")):
            try:
                call("import?path=" + quote(str(refused)), b"")
                raise AssertionError("only an existing csv or xlsx file by absolute path may be read")
            except HTTPError as error:
                assert error.code == 400
    # A workbook cell formatted as a date arrives as its serial number, or as a date when the user asks for dates.
    with tempfile.TemporaryDirectory() as folder:
        for flag in ("false", "true"):
            book = Path(folder) / ("dated_" + flag + ".xlsx")
            write_dated_workbook(book)
            headers["X-PlussBI-Import-ExcelDates"] = flag
            state = call("import?path=" + quote(str(book)), b"")
            del headers["X-PlussBI-Import-ExcelDates"]
            assert ("day" in state["dateColumns"]) == (flag == "true"), (flag, state["dateColumns"])
            assert ("day" in state["numericColumns"]) == (flag == "false"), (flag, state["numericColumns"])
    # A table added by path remembers its file: Refresh reads it again, and a refused call changes nothing.
    with tempfile.TemporaryDirectory() as folder:
        feed = Path(folder) / "feed.csv"
        feed.write_text("k,v\na,1\nb,2\n")
        call("import?path=" + quote(str(feed)), b"")
        feed.write_text("k,v\na,1\nb,2\nc,3\nd,4\n")
        try:
            call("refresh", b"")   # another table's file is gone: the whole refresh is refused, naming it
            raise AssertionError("a refresh must change nothing when a file is gone")
        except HTTPError as error:
            assert error.code == 400 and b"Table ledger" in error.read()
        call("refresh?table=feed", b"")
        assert len(call("grid?start=0&count=10")["rows"]) == 4
        feed.write_text("")
        try:
            call("refresh?table=feed", b"")
            raise AssertionError("an empty file must not replace the rows")
        except HTTPError as error:
            assert error.code == 400
        assert len(call("grid?start=0&count=10")["rows"]) == 4
        try:
            call("refresh?table=nothing", b"")
            raise AssertionError("an unknown table has nothing to read again")
        except HTTPError as error:
            assert error.code == 400
    if controls:
        headers["X-PlussBI-Filename"] = "controls.csv"
        state = call("import", b"Month,Region,Units,Revenue\nJanuary,East,1,100\nFebruary,West,2,200\nMarch,East,3,300\n")
        with tempfile.TemporaryDirectory() as folder:
            fixture = Path(folder) / "state.json"
            state["plots"] = first["plots"]
            fixture.write_text(json.dumps(state))
            subprocess.run(["node", Path(__file__).with_name("EditorControlsTest.cjs"), fixture], check=True)


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as folder:
        with subprocess.Popen([sys.argv[1], "--no-browser", Path(folder) / "sample.pbw"],
                              stdout=subprocess.PIPE, text=True) as editor:
            try:
                check(editor.stdout.readline().strip().split()[-1], "--controls" in sys.argv[2:])
            finally:
                editor.terminate()
