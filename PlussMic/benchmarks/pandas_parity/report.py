#!/usr/bin/env python3
"""Writes Benchmarks/PlussMic/PANDAS_PARITY_BENCHMARKING.md from the results.json that run.py produced.

Every number in the report comes from that file. Tables carry `@@TABLE[key]` titles and the prose points at them with `@@REF[key]`;
`number_tables` (PlussAI/tools/parity/tables.py) turns both into numbered titles and references.

Usage: report.py [--results results.json] [--out ../../../Benchmarks/PlussMic/PANDAS_PARITY_BENCHMARKING.md]
"""
import argparse, json, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "PlussAI", "tools", "parity"))
from tables import number_tables  # noqa: E402

CORE_METHODS = {
    ("series", "sum"): ["shelf/sum"], ("series", "mean"): ["shelf/mean"], ("series", "std"): ["shelf/std"],
    ("series", "var"): ["shelf/var"], ("series", "min"): ["shelf/min"], ("series", "max"): ["shelf/max"],
    ("series", "median"): ["shelf/median"], ("series", "nunique"): ["shelf/ndistinct"], ("series", "corr"): ["shelf/corr"],
    ("series", "cumsum"): ["shelf/cumsum"], ("series", "shift"): ["shelf/shift"], ("series", "diff"): ["shelf-ts/diff"],
    ("series", "abs"): ["shelf/abs"], ("series", "add"): ["shelf/add"], ("series", "mul_scalar"): ["shelf/mul"],
    ("series", "clip"): ["shelf/clip"], ("series", "fillna"): ["shelf/fillnull"], ("series", "dropna"): ["shelf/dropnull"],
    ("series", "filter"): ["shelf/filter"], ("series", "sort"): ["shelf/arrange"], ("series", "rank"): ["shelf/rank"],
    ("series", "quantile"): ["shelf/percentiles"], ("series", "rolling_mean"): ["shelf-ts/rolling"],
    ("series", "ewm_mean"): ["shelf-ts/ewm"],
    ("frame", "sum"): ["dataframe/sum"], ("frame", "mean"): ["dataframe/mean"], ("frame", "std"): ["dataframe/std"],
    ("frame", "corr"): ["dataframe/corr"], ("frame", "group_sum"): ["dataframe-group/by", "dataframe-group/sum", "dataframe/group"],
    ("frame", "group_mean"): ["dataframe-group/mean"], ("frame", "group_count"): ["dataframe-group/count"],
    ("frame", "sort"): ["dataframe/sort", "dataframe-sort/by", "dataframe-sort/yield"], ("frame", "filter"): ["dataframe/filter"],
    ("frame", "merge"): ["dataframe/unify"], ("frame", "dropna"): ["dataframe/dropnull"], ("frame", "fillna"): ["dataframe/fillnull"],
    ("frame", "cumsum"): ["dataframe/cumsum"], ("frame", "shift"): ["dataframe/shift"], ("frame", "rank"): ["dataframe/rank"],
    ("frame", "drop_duplicates"): ["dataframe/drop_duplicates"],
}

FAMILY_TITLES = {
    "core": "Everyday calls",
    "elementwise": "Element-wise arithmetic, comparison, logic and mathematics",
    "reductions": "Statistics, cumulative statistics, ranking, correlation",
    "text": "Text",
    "calendar": "Dates and times",
    "missing": "Missing values, duplicates and row picking",
    "group": "Group-by",
    "sort": "Sorting",
    "window": "Time series: shifts, returns, rolling, expanding and exponential windows",
    "reshape": "Reshaping: pivot, pivot table, stack, lengthen, transpose and the contingency table",
    "merge": "Combining tables: unify, extend, join and combine",
    "labels": "Case labels: sets, find, has, duplicates, frequencies, sorting and aligning",
    "sql": "SQL statements on a table: select, aggregate, group, join",
    "io": "Reading and writing CSV, tab-separated text and JSON files",
    "access": "Casts, per-cell callbacks and the table methods that rebuild, select or reshape columns",
    "ts": "Time series on two axes: arithmetic and comparison, reindexing, gap filling, sorting by time, z-scores, weighted windows, resampling",
}

# One paragraph of method for a family, written under its heading.
FAMILY_NOTES = {
    "io": """These calls read and write a file of 200,000 rows (an id, a city, an amount with an empty cell in one row of 17, a quantity). The input files are written by pandas,
so each reader reads a file made by the other library; each writer saves the table that was read from the CSV file, and the pandas side reads the saved file
back and compares it with the values that were saved. The pandas time is the time of its own reader or writer on the same data. Excel and Parquet files are not
compared here.

Defect found by this family and fixed: `load_txt` with a tab as its separator (`Config{{"sep", "\t"}}`) read the separator as empty text, because the separator text was
trimmed of white space first, and fell back to splitting on runs of white space; an empty cell between two tabs vanished and the cells after it moved one column left
(the amount of the next column landed in the amount column). A single-character separator is now used as written (a test covers it).

By design, `save_json` writes indented records (an option turns the indentation off), so its file is several times larger than the compact file pandas writes, and
it takes longer. `load_txt` reads a delimited file through the same reader as `load_csv` and only falls back to the whitespace and fixed-width record path for a layout
that has no delimiter.
""",
    "access": """These calls run on 200,000 rows (the callbacks `map` and `transform` on 20,000, since each cell goes through a function). The casts turn text into
numbers, numbers into text codes, ISO text into instants and nanosecond counts into durations; the pandas side makes the same values with `to_numeric`,
`astype(str)`, `to_datetime` and `to_timedelta`. The table methods take the same frame of an id, a city (fifty values), an amount with a masked cell in one row
of 17, a quantity and a group of 1,000 values. `has` of a number is missing where the cell is missing (pandas answers false; compared as missing).

Defects found by this family and fixed: a `query` over a column with missing cells copied the whole validity mask for every row, so a text query of 200,000 rows took
81 seconds (now 10 milliseconds; a test covers the answer); `fillnull_` on a column filled the cells that had a value and kept the missing ones, the opposite of
`fillnull` (it now takes the same path; a test covers it); `encode` named each one-hot column with the internal key of the level, so the names held a control
character where the level text belongs (`city_` plus a hidden byte plus `c00`), and now carry the plain text of the level; casting text to instants matched each
text against a regular expression to find the zone suffix, and now reads the last characters of the text (the same suffixes, 14 times faster).
`equals` compared every cell as text; it now compares cells in place for numbers and text. `unstack` put the cells of a sorted pivot under the wrong columns whenever the
pivoted values were first met in a different order than their sorted order (with terms `mid` then `final`, the `final` column held the `mid` scores; the reference page
showed the swapped values); it now maps each first-seen value to its sorted place, and takes each output column with one gather instead of one take per cell (40,000 rows
of five terms went from 411 to 22 milliseconds; a test covers the order and a missing cell). Column selection with `prefix` and `suffix` adds the text to every name
(pandas `add_prefix`, `add_suffix`), not a filter. The pandas `select_dtypes("number")` also returns time-delta columns, because NumPy's time-delta type derives from its
integer type; the comparison selects integer and floating types explicitly.

The second half of this family runs on 200,000 rows with a frame of text, number, instant and duration columns: column selection by name and by type, case selection (a row,
a slice, a take, a mask, a label, a pick), contingency tables of city, channel and weekend, the labels of a column and of a table (a flat label, and two levels joined by `/`),
`unstack` of 40,000 students over five terms, sorting a column and a table within groups, and aligning a column to new labels. Level and label calls compare the features and the
composite label text; a pandas MultiIndex does not build that text, so the pandas side builds it after the timing, which favours pandas. A case slice in pandas returns a view
(no copy), so `case_slice` is slower here by the cost of copying 100,000 rows.

Defects found while making these calls faster: `equals` compared every cell as text (114 times pandas for two frames that differ in one cell, 13 times for equal ones); it
now compares cells in place, column by column and side by side, and stops at the first difference (1.6 and 0.9 times). `tally` and `update` counted groups through text keys (14 times);
`tally` now groups by cell codes and writes the key text once per distinct group (0.9 times), `update` aligns by label codes (1.8 times). Matching labels with `match`, `align` and `conform`
paired labels through text keys for every column; the pairing is now one binary search per label, shared by every column (`match` unite 0.5 times, `conform` 2.0, `align` 3.4). A
`query` comparison of a number column with a number evaluated each row through a callback; it now compares the column once. `bucketize` compared the column with every bin edge in turn
(4.8 times); it now searches the edges once per value (0.4 to 0.5 times), and `fill_gaps` with zero or a constant replaces the gaps in one pass (0.5 to 0.7 times). `weigh` built a window matrix and reduced it (5 to 6 times); it now reads each window once (0.2 to 0.4 times). The types gained views for this: `Note::narrow` of the first axis shares the text, and `Timeline::slice` and `Duration::slice` share the stored ticks.

Further changes to the types and the table layers: the case labels written by a two-level `stack` or `unstack` are built piece by piece in parallel, whole numbers and text are written straight into the new label column, and the names of the stacked features share one copy of their text and the blocks are joined in parallel (`stack` 15 to 4 times). A pivot table groups its rows and columns by the cells themselves instead of by a text key per row, and each output column reads only the rows of its own column group (`pivot` 4.8 to 2.1 times); because the groups are exact, two real numbers that differ beyond the twelfth digit are now two groups, where the old text key merged them. A contingency table of text keys groups by the text without the general row comparison (contingency slices 3.1 to 1.4 times). A grouped time window finds the latest time of each group in one pass over the columns, tests every row against its group's window and aggregates only the rows kept (3.5 to 0.7 times); the same result is reached with an explicit anchor, which keeps the general route, and a test compares the two. `resample` computed the bins of its axis four or five times for one call; the axis now keeps the bins of its last resampling, the mean reads sum and count in one pass, and building the ordered axis no longer branches per cell (`resample` mean 1.8 to 0.9, sum 1.0 to 0.6, first 2.4 to 1.2; the as-of `align_to` and `add` 4 to 1.0-1.5 times). Sorting or grouping by instants or durations read the whole column to compare two cells; `Shelf` now reads the cell in place. A frame whose case labels are instants compared a mask's labels with its own as text, row by row; it now compares the ticks.

Calls that stay above twice the pandas time, with the cause of each: `map`, `transform` and `labels_map`/`label_map` (the callback builds a one-cell value for each of the
20,000 cells, and the call to the user's function costs most of the time, so only the bookkeeping around the callback could shrink), `stack` (pandas builds its multi-level index lazily, this writes the case-label text of every cell, 400,000 labels, in parallel), `align` of case labels (every column is rebuilt) and the `last` and `asfreq` resamplers of a frame (one value is picked for every bucket and every column is rebuilt).
""",
    "ts": """These calls run on a column of 200,000 observations about a minute apart, never at an exact multiple of it, with a masked cell in one row of 13 and a
gap of fifty minutes after every thousand rows, so five-minute buckets include empty ones. The second axis holds every second instant of the first (exact
matches), or the same instants 25 seconds later (no exact match, for the as-of modes: backward, forward and nearest). Arithmetic and comparison across two
axes pair the cells by instant, as pandas does when it reindexes the right side onto the left; a comparison is missing where either side is missing or has no
instant to match, and pandas answers false there. Gap filling takes pandas's `ffill` and `bfill` of the same column. The z-score uses a window of 20 rows
with the sample deviation, as pandas's rolling `std`. A resampled sum or mean skips a missing cell, a bucket with no observation sums to 0 (pandas the
same) and has no mean. The grouped window calls take the trailing two hours of each of 2,000 groups; the pandas side finds each group's last instant and
aggregates what lies after two hours before it. The frame calls run on two columns.

Defects found by this family and fixed: a resampled `sum` or `mean` returned a missing bucket whenever one cell of the bucket was missing, where the other
aggregates and pandas skip it (a test and the reference page cover it); `zscore_rolling` did the same for every window that held a missing cell, and it now
skips the cell as `rolling` does; the Shelf reference page called its deviation a population deviation although the code, `rolling` and pandas all use the sample deviation.
The speed ratios of the first run (gap filling about 270 times, arithmetic across two axes 8 times, the z-score 13 times) came from a doubling scan that
reads the whole column 17 times, two hash tables of vectors built for every exact match, and a window statistic that costs 27 to 51 ms for 200,000 cells;
each now runs in one pass over the column. After the second pass the as-of alignments of a frame and the resampler's `ffill`, `bfill`, `asfreq` and `nearest` build the matching once and gather every column from it (the resampler's `ffill`
and `bfill` went from 11 times pandas to about 6, `asfreq` from 9 to 4.6, `nearest` from 4.3 to 2.3). The calls that stay slower than pandas are the as-of alignments of a single
column (the matching kernel validates that the axes are ordered), the grouped windows (the window mask and the group aggregation are two passes over the table),
and `resample`/`resampler` of mean, first and last.""",
    "sql": """Both sides run the same statements on SQLite. PlussMic loads the table into the engine, runs the statement and reads the result back in one call
(`sql().execute`); the pandas side writes the table into an in-memory SQLite database with `to_sql`, runs the statement with `read_sql_query` and closes the
connection, so the whole call is timed on both sides. The table has 200,000 rows (`id`, a key `k` with 25,000 values, `v` with a missing cell in one row of 11,
and `w`); the second source holds the keys 5,000 to 29,999 once each. Every statement orders its result, so the rows are compared as they come; a missing
cell reads NULL in the engine and NaN in pandas.""",
    "merge": """The left table has 200,000 rows (`id`, a key `k`, a second key `j`, `v` with a missing cell in one row of 11, and `w`); the right tables are
smaller and share part of the keys. `unify` covers inner, left, right, outer, left-only, right-only and cross joins, two keys, keys of different names
and keys that repeat; `extend` covers the case rules `unite`, `common`, `keep_left`, `keep_right` and fresh cases; `join`, `combine` and `update` run on
two tables whose cases pair in order. Tables of a join are compared after sorting the rows on every column, because the libraries order the rows of a
join differently.""",
    "labels": """The label calls run on 1,000,000 case labels (numbers that repeat, and a second level for the two-level sort). Each call is compared with the
pandas call on the index of the same column. `fillnull` on labels returns the whole column with its label cells filled, and the labels here have no missing cell, so its pandas side is a copy of
the column; it takes about 0.35 ms against 0.12 ms for the copy, the cost of rebuilding the labelled column. Label methods that have no pandas call to compare with (`levels`, `codes`,
`names`, `rename`, `swap`, `order`, `drop`, `map`) are not in this family and are listed as not yet compared.""",
    "reshape": """The reshape calls run on a table of 200,000 rows with `r` (1,000 values), `c` (10 values), `v` (no missing cell) and `w` (a missing cell in one
row of 31). Every pair of `r` and `c` holds 20 rows, so the pivot tables aggregate; `pivot` runs on the first 10,000 rows, where every pair occurs once
(it refuses a pair that repeats). The pivot results are compared cell by cell with the columns named by the values of `c`; the row names of PlussMic are
case labels, and the pandas row index is not compared. `stack` and `lengthen` are compared on the value column (`lengthen` also on `r` and `c`), and
`transpose` runs on a table of 2,000 rows and 50 columns. The contingency table counts the rows of every pair.""",
    "window": """The window calls run on a column `a` (a missing cell in one row of 31) and on `b`, with 1,000,000 rows. A moving window of 10 rows (1,000 for
`mean_wide`) has one observation as its least (`min_periods=1`) unless the row names `min_count`; `std` and `var` need two. The returns calls run on
`b` shifted above zero so that the ratios and logarithms are defined. The exponential calls use `alpha` 0.1 (0.9 for `alpha_large`); `not_adjusted`
is pandas's `adjust=False` and `ignore_nulls` is `ignore_na=True`. The frame calls run on two columns and are compared column by column.""",
    "group": """Every key has 1,000 rows. The key `k` has 1,000 values, `j` has 3, and `kn` is `k` with the missing cells of `a`. The column `mu` has one value that
is the most common in every key, so `mode` has one answer. In `r3` two values tie exactly in every key, so `mode_ties` returns two rows per key. The group
tables are compared after sorting both sides on the key columns, because the two libraries order the groups differently (`transform` and `filter` keep the
order of the rows and are compared as they are). `filter` keeps two groups of every three. The Shelf calls group one value column by a key Shelf.""",
    "missing": """The missing-value calls run on columns built the same way on both sides. `a` has a missing cell (NULL) in one row of 31, and `runs` has gaps five
cells long, so the `limit` options of the gap-filling calls take effect. `cx` holds NaN, +inf and -inf values and no missing cells, `cy` holds more NaN,
and `mixed` is `cx` with the missing cells of `a`. PlussMic keeps a NULL (no value) apart from a NaN (a value), and pandas does not, so each test
runs on the column that has only the kind it asks about, and the calls that cover both (`invalid`, `fillinvalid`, `dropinvalid`) run on `mixed`. The
row-picking calls take 100,000 rows, and `top` and `bottom` take 1,000.""",
    "calendar": """The date calls run on the first 500,000 rows of a column of instants that start at 2020-09-13 12:26:40 UTC and advance by 2,113 seconds a row,
so they cross about 33 years including leap days, month ends and daylight-saving changes, with one row in 40 missing. A second column is 36 hours
later. A result that is a timestamp is compared as whole seconds since the epoch, and a text result through a checksum of each string. The pandas
side converts time zones with Python's `zoneinfo` rules: pandas's default time zone handling stops its daylight-saving table at the year 2037, and
this data runs past it. `span` in days is a count of whole days in PlussMic (the reference says so), so it is compared with the whole days of
pandas's time difference.""",
    "sort": """The sorting calls run on the columns `a` (a missing cell in one row of 31), `b` (all different) and `k` (1,000 values, so many rows tie), on `k` with `b` as two
keys, and on 200,000 text values (5,000 distinct, so they tie). Both sides use a stable sort, so rows that tie keep their order and the whole result is
compared row by row: the sorted columns, or for `order` the position of every row. `nulls_first` and `nulls_last` place the missing cells of `a`; pandas
answers with its own `na_position`. `head` and `tail` take 1,000 rows of the sorted table. The text results are compared through a checksum of each string.""",
    "text": """The text calls run on the first 200,000 rows of a text column built the same way on both sides: three spellings of "item", a number and a
suffix, with spaces around them, and one row in 50 missing. The `normalize` and `encode` calls run on a second column that mixes the composed and
the decomposed spelling of "café". The `indicate` call runs on a third column of two tags from a list of six, separated by a bar.
A text result is compared through a checksum of each string (the crc32 of its bytes plus 2^32 times its length), which both sides compute after
the clock stops, so a result agrees only when every string is the same.
The Linux build used for this run has no Unicode backend, so the ten calls that run on the second column or change the case of a non-ASCII cell (`normalize`
in its four forms, `direct_normalize`, and `lower`, `upper`, `casefold` and `titlecase` of a table) raise `non-ASCII text requires a Unicode backend` and have no
result; the same calls agree with pandas on macOS.""",
}


def methods_of(r):
    if r.get("family", "core") == "core":
        return CORE_METHODS[(r["group"], r["op"])]
    base = r["op"].split("__")[0]
    if r.get("family") == "sort":
        op = r["op"]
        if r["group"] == "series":
            if base == "arrange":
                return ["shelf/arrange"]
            return ["dataframe-sort/order", "dataframe-sort/by"] + (["dataframe-sort/nulls_first"] if "nulls_first" in op else [])
        if base == "arrange":
            return ["dataframe/arrange"]
        out = ["dataframe-sort/by", "dataframe-sort/yield", "dataframe/sort"]
        for word, method in (("descending", "desc"), ("ascending", "asc"), ("nulls_first", "nulls_first"), ("nulls_last", "nulls_last"),
                             ("then", "then"), ("head", "head"), ("tail", "tail")):
            if word in op:
                out.append("dataframe-sort/" + method)
        return out
    if r.get("family") == "window":
        return [("shelf-ts/" if r["group"] == "series" else "dataframe-ts/") + base]
    if r.get("family") == "group":
        side = "shelf-group/" if r["group"] == "series" else "dataframe-group/"
        return [side + base, side + "by"]
    if r.get("family") == "text":
        if base.startswith("direct_"):
            return [("shelf/" if r["group"] == "series" else "dataframe/") + base[7:]]
        return [("shelf-note/" if r["group"] == "series" else "dataframe-note/") + base]
    if r.get("family") == "ts":
        if base.startswith("resampler"):
            return ["dataframe-ts-resample/" + r["op"].split("__")[1]]
        if base == "window" and r["group"] == "frame":
            return ["dataframe-ts-window/" + r["op"].split("__")[1]]
        return [("shelf-ts/" if r["group"] == "series" else "dataframe-ts/") + base]
    if r.get("family") == "access":
        head, _, rest = r["op"].partition("__")
        name = head + ("_" if rest.startswith("_") else "")
        if name.startswith("cast_"):
            return [("shelf-cast/" if r["group"] == "series" else "dataframe-cast/") + name[5:]]
        if name == "window" and r["group"] == "frame":
            return ["dataframe-ts/window"]
        if name == "get":
            return ["dataframe/get"]
        for prefix, folder in (("feataxis_", "dataframe-feataxis/"), ("case_", "dataframe-case-study/"), ("contingency_", "dataframe-contingency/"),
                               ("labels_", "dataframe-label/"), ("label_", "shelf-label/")):
            if name.startswith(prefix):
                return [folder + name[len(prefix):]]
        if name.startswith("sort_"):
            return [("shelf-sort/" if r["group"] == "series" else "dataframe-sort/") + name[5:]]
        return [("shelf/" if r["group"] == "series" else "dataframe/") + name]
    if r.get("family") == "labels":
        return [("shelf-label/" if r["group"] == "series" else "dataframe-label/") + base]
    if r.get("family") == "sql":
        return ["dataframe-sql/execute"]
    if r.get("family") == "calendar":
        return [("shelf-timeline/" if r["group"] == "series" else "dataframe-timeline/") + base]
    return [("shelf/" if r["group"] == "series" else "dataframe/") + base]


def sci(x):
    return "n/a" if x is None else ("0" if x == 0 else f"{x:.1e}")


def ms(x):
    return "n/a" if x is None else f"{x:,.2f}"


def ratio(r):
    return None if not r["pluss_ms"] or not r["pandas_ms"] else r["pluss_ms"] / r["pandas_ms"]


def fmt_ratio(x):
    return "n/a" if x is None else f"{x:.2f}"


def table(rows, head, line):
    out = ["| " + " | ".join(head) + " |", "| " + " | ".join(["---"] * len(head)) + " |"]
    out += ["| " + " | ".join(line(r)) + " |" for r in rows]
    return "\n".join(out)


def name_of(r):
    return f"`{r['op'].replace('__', ' ')}`" if "__" in r["op"] else f"`{r['op']}`"


def slow_list(rows, n):
    worst = sorted((r for r in rows if ratio(r)), key=ratio, reverse=True)[:n]
    return ", ".join(f"{name_of(r)} ({ratio(r):.1f} times)" for r in worst)


def fast_list(rows, n):
    best = sorted((r for r in rows if ratio(r) and ratio(r) < 1.0), key=ratio)[:n]
    return ", ".join(f"{name_of(r)} ({1 / ratio(r):.1f} times faster)" for r in best)


def is_ok(r):
    return r["status"].startswith("match")


def coverage(rows):
    """Returns (list of per-method records, per-family summary)."""
    import coverage as cov
    by_method = {}
    for r in rows:
        for m in methods_of(r):
            by_method.setdefault(m, []).append(r)
    records, summary = [], {}
    for family, directory, label, method, call, reason in cov.table():
        key = f"{directory}/{method}"
        got = by_method.get(key, [])
        if call is None and "not installed" in reason:
            status = "not yet compared"
        elif call is None:
            status = "no pandas equivalent"
        elif reason == cov.STORED:
            status = "stored value, not timed"
        elif not got:
            status = "not yet compared"
        elif all(is_ok(r) for r in got):
            status = "compared, agrees"
        else:
            status = "compared, differs"
        records.append((family, directory, label, method, call, reason, status, got))
        row = summary.setdefault(family, {"methods": 0, "agrees": 0, "differs": 0, "pending": 0, "none": 0, "stored": 0})
        row["methods"] += 1
        row[{"compared, agrees": "agrees", "compared, differs": "differs", "not yet compared": "pending",
             "no pandas equivalent": "none", "stored value, not timed": "stored"}[status]] += 1
    return records, summary


# A method whose results differ from pandas is not automatically a defect. Each entry says which of the four it is, with the evidence:
# (family, method) -> (verdict, evidence), the verdict one of "by design", "pandas quirk", "defect" (fixed with a test), "unresolved".
# Nothing differs beyond the conventions below, so the table is empty; add an entry here when a call is found to differ.
DIFFERENCE_VERDICTS = {
    ("Shelf calendar", "span"): ("by design", "`span` in days counts fully elapsed days and truncates toward zero, so a span of minus one and a half days is -1; pandas "
                                  "`Timedelta.days` floors it to -2. Spans that run forward agree (the mode `Complete` of the span options says this)"),
}


def verdict_of(family, method, reason, status, got):
    """The verdict column of the coverage table: what the status means for a reader who is asking whether the library or pandas is right."""
    if status == "no pandas equivalent":
        return "by design: no counterpart"
    if status == "stored value, not timed":
        return "agrees by definition: both return the value the object already holds; not timed"
    if status == "not yet compared":
        return "unresolved: not compared, " + reason if "not installed" in reason else "unresolved: not yet compared"
    designs = [r for r in got if r["status"] == "match (missing by design)"]
    if status == "compared, agrees" and not designs:
        return "agrees"
    if status == "compared, agrees":
        return "agrees; by design, a missing input stays missing where pandas answers false"
    kind, evidence = DIFFERENCE_VERDICTS.get((family, method), ("unresolved", "a difference with no verdict yet"))
    return f"{kind}: {evidence}"


def write_coverage(records, path):
    lines = ["# Method coverage of the pandas comparison", "",
             "Every public `Shelf` and `DataFrame` method (and the methods of their accessors) with the pandas call it is compared with, or the",
             "reason there is none. This file is written by `report.py`; the statuses come from `results.json`.", "",
             "A call that differs from pandas is not automatically a defect. The Verdict column says which it is: *agrees*; *by design* (the library",
             "answers differently on purpose, or has no counterpart); *pandas quirk* (pandas is the odd one, with the evidence); *defect* (fixed, with a test);",
             "or *unresolved* (not yet compared, or a difference nobody has judged).", "",
             "| Family | Method | pandas call | Status | Verdict | Calls that cover it |", "| --- | --- | --- | --- | --- | --- |"]
    for family, directory, label, method, call, reason, status, got in records:
        used = ", ".join(f"`{r['op'].replace('__', ' ')}`" for r in got) if got else ""
        verdict = verdict_of(family, method, reason, status, got)
        lines.append(f"| {family} | `{method}` | {('`' + call + '`') if call else reason} | {status} | {verdict} | {used} |")
    open(path, "w").write("\n".join(lines) + "\n")


SPEED_BEFORE = [  # (family, group, op, PlussMic ms, pandas ms) of the first run, before the fixes
    ("core", "frame", "filter", 848.0, 6.67), ("core", "series", "shift", 13.0, 0.85), ("core", "frame", "shift", 36.0, 2.16),
    ("core", "series", "quantile", 190.6, 9.16), ("core", "frame", "sum", 31.3, 2.57), ("core", "frame", "drop_duplicates", 68.6, 4.88),
    ("reductions", "series", "any__mixed", 2.2, 0.0027), ("reductions", "series", "all__mixed", 2.2, 0.0029),
    ("reductions", "series", "any__false", 2.2, 0.0155), ("reductions", "series", "all__true", 2.2, 0.0184),
    ("reductions", "frame", "sum__keepnull", 17.3, 0.59), ("reductions", "frame", "mean__keepnull", 17.3, 0.52),
    ("reductions", "series", "percentiles__five", 175.5, 9.68), ("reductions", "frame", "percentiles__five", 349.0, 20.28),
    ("missing", "frame", "mask__plain", 524.9, 6.32), ("missing", "frame", "put__scalar", 543.9, 4.41),
    ("missing", "frame", "put__shelf", 544.0, 13.17), ("missing", "frame", "dropinvalid__any", 566.4, 7.96),
    ("missing", "frame", "slice__plain", 15.3, 0.026), ("missing", "series", "nnull__plain", 5.4, 0.51),
    # later passes: the ratios of the run that came before them
    ("core", "series", "diff", 15.62, 0.905),
    ("reductions", "series", "csmax__plain", 16.21, 0.865),
    ("reductions", "series", "csmin__plain", 15.66, 0.842),
    ("core", "series", "nunique", 26.57, 3.604),
    ("core", "series", "max", 10.26, 1.917),
    ("core", "series", "min", 10.22, 1.959),
    ("core", "series", "median", 30.01, 6.331),
    ("missing", "frame", "dropnull__all", 18.26, 1.422),
    ("missing", "series", "distinct__plain", 30.84, 5.438),
    ("missing", "series", "freq__plain", 31.20, 4.600),
    ("text", "series", "lower__plain", 56.81, 11.952),
    ("text", "series", "upper__plain", 56.93, 16.509),
    ("text", "series", "casefold__plain", 57.49, 11.904),
    ("text", "series", "chars__tail", 87.61, 18.137),
    ("text", "series", "chars__window", 88.73, 19.720),
    ("text", "series", "count__literal", 203.68, 39.642),
    ("text", "series", "matches__search", 190.22, 35.126),
    ("missing", "series", "top__plain", 30.03, 7.362),
    ("missing", "series", "bottom__plain", 29.84, 6.715),
    ("missing", "frame", "isnan__plain", 6.78, 1.289),
    ("reductions", "series", "corr__kendall", 20.64, 1.454),
    ("group", "frame", "sum__keepnull", 103.28, 14.411),
    ("group", "series", "transform__op", 39.63, 9.350),
    ("group", "frame", "transform__specs", 75.44, 18.762),
    ("missing", "series", "ffill__plain", 4.02, 1.275),
    ("missing", "series", "bfill__plain", 3.90, 0.841),
    ("reductions", "frame", "all__true", 8.80, 1.254),
    ("reductions", "frame", "any__mixed", 7.46, 1.191),
    ("reductions", "frame", "describe__plain", 174.91, 33.712),
    ("reductions", "series", "describe__plain", 87.64, 20.735),
    ("elementwise", "series", "pow__scalar", 12.65, 2.451),
    ("elementwise", "frame", "pow__scalar", 22.57, 3.319),
    ("missing", "frame", "top__plain", 65.80, 11.492),
    ("missing", "frame", "bottom__plain", 66.31, 10.864),
    # fourth pass: the ratios of the run that came before it
    ("core", "series", "dropna", 8.896, 2.6627),
    ("core", "series", "ewm_mean", 34.774, 6.6874),
    ("core", "frame", "corr", 24.685, 7.4542),
    ("core", "frame", "merge", 71.761, 27.0471),
    ("calendar", "series", "isnat__plain", 0.659, 0.2588),
    ("missing", "series", "dropnan__plain", 7.101, 2.6172),
    ("missing", "series", "dropinf__plain", 7.021, 2.6744),
    ("missing", "series", "dropposinf__plain", 8.576, 2.9585),
    ("missing", "series", "dropneginf__plain", 8.263, 2.7843),
    ("missing", "frame", "take__plain", 1.712, 0.4269),
    ("reductions", "series", "count__values", 2.405, 0.3955),
    ("reductions", "frame", "count__cases", 4.215, 1.1160),
    ("reductions", "frame", "csmax__cases", 19.522, 4.3996),
    ("reductions", "frame", "csmin__cases", 19.581, 4.4047),
    ("reductions", "frame", "corr_with__pearson", 137.684, 43.3344),
    ("reductions", "frame", "covar__ddof1", 39.657, 8.1738),
    ("reductions", "frame", "covar__complete", 39.623, 6.6697),
    # fifth pass: the ratios of the run that came before it (the fourth pass)
    ("core", "series", "filter", 2.929, 1.8908),
    ("core", "series", "rolling_mean", 21.534, 10.5151),
    ("reductions", "series", "matmul__plain", 1.317, 0.1765),
    ("reductions", "series", "mode__tied", 13.631, 4.2102),
    ("reductions", "series", "mode__single", 8.227, 4.7643),
    ("reductions", "series", "rank__lowest", 182.079, 111.9557),
    ("reductions", "series", "rank__nulls_bottom", 115.784, 76.5458),
    ("reductions", "frame", "mode__single", 17.864, 11.5630),
    ("reductions", "frame", "rank__lowest", 318.094, 138.3123),
    ("reductions", "frame", "rank__dense", 277.116, 137.8697),
    ("missing", "series", "nposinf__plain", 1.747, 1.0068),
    ("missing", "series", "nneginf__plain", 1.684, 0.9590),
    ("missing", "series", "fillinvalid__plain", 3.762, 1.9742),
    ("missing", "series", "dropinvalid__plain", 8.314, 4.8131),
    ("missing", "frame", "fillposinf__plain", 4.986, 2.8737),
    ("missing", "frame", "dropneginf__any", 8.957, 5.4222),
    ("group", "series", "transform__specs", 44.825, 20.8182),
    # sixth pass: the ratios of the run that came before it
    ("text", "series", "has__regex", 98.541, 46.6641),
    ("text", "series", "extract__plain", 229.004, 117.9927),
    # seventh pass: the ratios of the run that came before it
    ("reshape", "frame", "stack__plain", 367.449, 0.82),
    ("reshape", "frame", "pivot__plain", 12.9325, 1.29),
    ("reshape", "frame", "pivot_table__sum", 20.9021, 7.46),
    # eighth pass: merge and labels, the ratios of the run that came before it
    ("merge", "frame", "unify__left", 19.3, 6.5),
    ("merge", "frame", "unify__two_keys", 48.0, 10.7),
    ("merge", "frame", "join__plain", 7.7, 0.58),
    ("merge", "frame", "combine__update", 31.7, 1.15),
    ("merge", "frame", "combine__update_fill", 32.0, 1.47),
    ("labels", "series", "has__values", 40600.0, 2.62),
    ("labels", "frame", "align__plain", 146.0, 1.49),
    ("window", "series", "lag__one", 0.574, 0.6742),
    ("window", "series", "lag__five", 1.446, 0.6678),
    ("window", "series", "lead__one", 1.546, 0.7275),
    ("window", "series", "diff__three", 1.086, 0.6944),
    ("window", "frame", "lag__one", 1.882, 0.3721),
    ("window", "frame", "lead__five", 1.896, 0.3708),
    ("window", "frame", "diff__one", 1.132, 0.9804),
    # window family: the ratios of its first run
    ("window", "series", "lag__one", 14.809, 0.6595),
    ("window", "series", "lag__five", 14.686, 0.6715),
    ("window", "series", "lead__one", 14.659, 0.6512),
    ("window", "series", "lead__five", 14.648, 0.6520),
    ("window", "series", "diff__three", 1.078, 0.6902),
    ("window", "series", "returns__positive", 17.250, 3.3675),
    ("window", "series", "returns__five", 17.280, 3.3989),
    ("window", "series", "log_returns__positive", 19.273, 3.7070),
    ("window", "series", "rolling__min", 27.080, 12.0903),
    ("window", "series", "rolling__max", 27.028, 11.3836),
    ("window", "series", "rolling__std", 43.368, 16.1797),
    ("window", "series", "rolling__var", 42.918, 14.5671),
    ("window", "series", "expanding__max", 28.012, 11.0709),
    ("window", "series", "ewm__std", 42.308, 9.1164),
    ("window", "series", "ewm__var", 41.872, 7.9343),
    ("window", "series", "ewm__not_adjusted", 10.575, 6.4604),
    ("window", "frame", "lag__one", 28.705, 0.3677),
    ("window", "frame", "lead__five", 29.110, 0.3720),
    ("window", "frame", "diff__one", 1.887, 0.9735),
    ("window", "frame", "returns__positive", 34.436, 9.1953),
    ("window", "frame", "log_returns__positive", 38.700, 8.7525),
    ("window", "frame", "rolling__min", 53.667, 27.9459),
    ("window", "frame", "rolling__max", 54.309, 27.2036),
    # time series on two axes: the ratios of the first run of the family
    ("ts", "series", "fill_gaps__forward", 72.21, 0.27), ("ts", "series", "fill_gaps__backward", 72.30, 0.26),
    ("ts", "frame", "fill_gaps__forward", 149.36, 0.94), ("ts", "frame", "fill_gaps__backward", 149.06, 1.00),
    ("ts", "series", "zscore_rolling__plain", 86.41, 6.62), ("ts", "frame", "zscore_rolling__plain", 85.45, 7.04),
    ("ts", "series", "add__exact", 12.99, 1.61), ("ts", "series", "div__exact", 13.00, 1.51),
    ("access", "frame", "query__expression", 81527.2, 1.41), ("access", "series", "cast_timeline__iso", 639.958, 112.969),
    ("access", "frame", "cast_timeline__iso", 1265.83, 225.316), ("access", "frame", "equals__same", 77.3888, 2.665),
    ("access", "frame", "equals__different", 59.3095, 0.281), ("access", "frame", "unstack__term", 411.578, 41.98),
    ("ts", "frame", "add__exact", 38.22, 4.24), ("ts", "frame", "align_to__exact", 40.23, 4.06),
    ("ts", "frame", "asfreq__last", 38.06, 2.57), ("ts", "frame", "insert_gaps__plain", 31.86, 2.05),
]


def family_speed_table(rows):
    out = ["| Family | Calls timed | Faster than pandas | Within twice | More than twice as slow |", "| --- | ---: | ---: | ---: | ---: |"]
    order = []
    for r in rows:
        if r["family"] not in order:
            order.append(r["family"])
    for f in order:
        x = [ratio(r) for r in rows if r["family"] == f and ratio(r)]
        out.append(f"| {f} | {len(x)} | {sum(v < 1.0 for v in x)} | {sum(1.0 <= v <= 2.0 for v in x)} | {sum(v > 2.0 for v in x)} |")
    return "\n".join(out)


def speed_table(rows):
    index = {(r["family"], r["group"], r["op"]): r for r in rows}
    lines = []
    for fam, grp, op, ms_before, pd_before in SPEED_BEFORE:
        r = index.get((fam, grp, op))
        if not r or not r["pluss_ms"]:
            continue
        lines.append((fam, grp, op, ms_before / pd_before, r["pluss_ms"] / r["pandas_ms"], ms_before, r["pluss_ms"]))
    out = ["| Family | Group | Call | Ratio before | Ratio after |", "| --- | --- | --- | ---: | ---: |"]
    for fam, grp, op, rb, ra, mb, ma in lines:
        out.append(f"| {fam} | {grp} | `{op}` | {rb:,.1f} | {ra:,.2f} |")
    return "\n".join(out)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--results", default=os.path.join(HERE, "results.json"))
    ap.add_argument("--out", default=os.path.join(ROOT, "Benchmarks", "PlussMic", "PANDAS_PARITY_BENCHMARKING.md"))
    args = ap.parse_args()
    data = json.load(open(args.results))
    meta, rows = data["meta"], data["rows"]
    for r in rows:
        r.setdefault("family", "core")
    matched = sum(is_ok(r) for r in rows)
    by_design = [r for r in rows if r["status"] == "match (missing by design)"]
    differing = [r for r in rows if not is_ok(r)]
    worst = max((r for r in rows if r["max_rel"] is not None), key=lambda r: r["max_rel"])
    top = max((r for r in rows if ratio(r)), key=ratio)
    faster = [r for r in rows if ratio(r) and ratio(r) < 1.0]
    close = [r for r in rows if ratio(r) and 1.0 <= ratio(r) <= 2.0]
    slower = [r for r in rows if ratio(r) and ratio(r) > 2.0]
    records, summary = coverage(rows)
    write_coverage(records, os.path.join(ROOT, "Benchmarks", "PlussMic", "PANDAS_PARITY_COVERAGE.md"))
    total = {k: sum(v[k] for v in summary.values()) for k in ["methods", "agrees", "differs", "pending", "stored", "none"]}

    def summary_line(f):
        v = summary[f]
        return [f, str(v["methods"]), str(v["agrees"]), str(v["differs"]), str(v["pending"]), str(v["stored"]), str(v["none"])]

    cov_rows = list(summary)
    cov_table = table(cov_rows, ["Family", "Methods", "Compared, agree", "Compared, differ", "Not yet compared", "Stored value, not timed", "No pandas equivalent"], summary_line)
    cov_table += f"\n| **All** | **{total['methods']}** | **{total['agrees']}** | **{total['differs']}** | **{total['pending']}** | **{total['stored']}** | **{total['none']}** |"

    def acc(r):
        base = r["op"].split("__")[0]
        variant = r["op"].split("__")[1] if "__" in r["op"] else ""
        what = {"series": "single column", "frame": "table"}[r["group"]]
        return [name_of(r), what, str(r["length"]), sci(r["max_abs"]), sci(r["max_rel"]),
                "agree" if r["status"] == "match" else ("agree; missing cells stay missing" if r["status"] == "match (missing by design)" else r["status"])]

    def perf(r):
        return [name_of(r), "single column" if r["group"] == "series" else "table", ms(r["pandas_ms"]), ms(r["pluss_ms"]), fmt_ratio(ratio(r))]

    acc_head = ["Call", "Object", "Result length", "Largest absolute difference", "Largest relative difference", "Result"]
    perf_head = ["Call", "Object", "pandas (ms)", "PlussMic (ms)", "PlussMic divided by pandas"]

    families = []
    for f in FAMILY_TITLES:
        frows = [r for r in rows if r["family"] == f]
        if frows:
            families.append((f, frows))
    sections = []
    for f, frows in families:
        fm = sum(is_ok(r) for r in frows)
        body = f"""## {FAMILY_TITLES[f]}

{FAMILY_NOTES.get(f, "")}

{fm} of the {len(frows)} calls in this family agree. @@REF[acc_{f}] gives the accuracy of each call and @@REF[perf_{f}] its time.

@@TABLE[acc_{f}] Accuracy: {FAMILY_TITLES[f].lower()}, PlussMic against pandas

{table(frows, acc_head, acc)}

@@TABLE[perf_{f}] Performance: {FAMILY_TITLES[f].lower()}, {meta['rows']:,} values

{table(frows, perf_head, perf)}
"""
        sections.append(body)

    design_text = ""
    if by_design:
        design_text = f"""## Where the two libraries differ by design

{len(by_design)} calls are counted as agreeing with a stated difference. A comparison, a logical operation or a similar call on a cell that is
missing returns a missing cell in PlussMic, and returns false in pandas (true for not-equal). The comparison pages of the
reference describe this: a missing value is never equal or unequal to anything, including another missing value. For these calls
the cells that are not missing are compared with the 1e-8 rule, and the missing cells of the result must be exactly the missing cells
of the input. The calls are: {", ".join(f"{name_of(r)} ({'table' if r['group'] == 'frame' else 'single column'})" for r in by_design)}.
"""

    pandas_note = """Two pandas behaviours are not reproduced by PlussMic and are not counted as differences. `DataFrame.cov(ddof=0)` in pandas uses
`ddof=1` whenever the frame holds a missing value, as its documentation says, while PlussMic's `DataFrame::covar` applies `ddof` always, so
the table covariance with `ddof=0` is compared on two columns without missing values. `DataFrame::matmul` raises an error when the frame holds a
missing value, so that call is compared on the rows that have none.
"""

    text = f"""# PlussMic and pandas: accuracy and speed

This report compares PlussMic's `Shelf` (one column of values) and `DataFrame` with the equivalent pandas `Series` and `DataFrame`
calls on the same data. It asks two questions of each call: does it return the same numbers, and how long does it take.

## What was measured

Both libraries read the same {meta['rows']:,} values from binary files written once by a script, so nothing differs in the input.
`a` is a column of doubles in which one value in 31 is missing, `b` is a column of doubles without missing values, and `k` is an
integer key with 1,000 distinct values. The table calls work on the columns together, or on `a` and `b` where the table says so.

Each call ran once to warm up and its result was kept for the comparison. It then ran {meta['repeats']} more times, and the table shows
the median of those times. Only the call itself is timed: turning a result into host numbers for the comparison happens after
the clock stops, and the pandas calls are timed the same way. Everything ran on {meta['node']}: {meta['cpu']}, {meta['cores']} cores,
{meta['memory_gb']} GB of memory, {meta['operating_system']}, built with {meta['compiler']}, Python {meta['python']}, pandas {meta['pandas']}, numpy {meta['numpy']}.
Nothing else ran on the node, so a time is the time of the call and not of a shared machine. PlussMic spreads a call over the {meta['cores']} cores where the
call can use them, and most pandas calls run on one core, so the ratios depend on the core count: a node with fewer cores gives larger ratios for the calls
that PlussMic runs side by side. The numbers describe this machine and these inputs, and a different machine will give different times.

The last column of each speed table, "PlussMic divided by pandas", is the PlussMic median time over the pandas median time for the same call. A value
above 1 means PlussMic took longer than pandas (slower), and a value below 1 means it took less time (faster): 2.00 is twice as slow and 0.50 is twice
as fast. The summary groups the calls as faster than pandas (below 1), within twice (1 to 2) and more than twice as slow (above 2). The "Ratio before"
and "Ratio after" columns of the speed-fix table read the same way.

A pair of results counts as agreeing when every value has a relative difference of at most 1e-8 against the pandas value
(the difference divided by the larger of 1 and the pandas value's size), infinite values are infinite with the same sign, and the missing
values sit in the same places. Group and join results are lined up by key before they are compared, because the two libraries may list the keys in a different order.

## Coverage

@@REF[coverage] counts the public methods of `Shelf`, `DataFrame` and their accessors that this comparison covers. {total['agrees']} of the
{total['methods']} methods are compared and agree, {total['differs']} are compared and differ, {total['pending']} have a pandas counterpart and are
not compared yet, {total['stored']} only return a value the object already holds (a count, a name or a type; listed and not timed, because timing a read of a stored number measures the clock), and {total['none']} have no pandas counterpart (the full list, with the pandas call or the reason for each method, is in
[`PANDAS_PARITY_COVERAGE.md`](PANDAS_PARITY_COVERAGE.md)).

@@TABLE[coverage] Accuracy: how many methods of each family are compared with pandas

{cov_table}

## Summary

Across {len(rows)} calls, {matched} agree and {len(differing)} do not. The largest relative difference among calls that have values to compare is {sci(worst['max_rel'])} (`{worst['op'].replace('__', ' ')}`).
PlussMic was faster in {len(faster)} calls, up to two times slower in {len(close)}, and more than two times slower in {len(slower)}. The widest gap is
{name_of(top)} on a {'single column' if top['group'] == 'series' else 'table'}, at {ratio(top):.1f} times the pandas time, so it is the first call to examine.
The slowest ten calls are {slow_list(rows, 10)}.

{design_text}
{pandas_note}
{chr(10).join(sections)}

## Differences found and fixed

The comparison found three real differences in PlussMic, and all are fixed with a test.

Missing timestamps. `tl().isnat()` showed a missing timestamp in the validity mask as missing, though the reference says its answer is never missing and
`isnat` is the call that asks whether a row is missing. It now reads true for such a row, as it does for a row that holds NaT.

Distinct values. `ndistinct`, `distinct`, `duplicated`, `repeated`, the distinct count of a table, `equals` and the group modes identified a
floating-point value by its text with 12 significant digits, so two doubles that differ only after the twelfth digit counted as one value.
On the 967,742 valid values of `a`, `ndistinct` was one lower than the pandas count. These calls now identify a value by the shortest text
that reads back as the same double (and treat -0 and 0 as one value), and a test checks values one step apart, and the two zeros.

Adjusted exponential mean. PlussMic computed it from
weights that grow like one over (1 minus alpha) to the power of the row number. With alpha 0.1 those weights pass the largest
double after about 6,700 rows, so every later value came out infinite and then missing, while pandas returned numbers. PlussMic now
adds the weights up in blocks short enough to stay inside the double range and carries the running sums from one block to the next,
for the mean and for the variance and standard deviation that use the same weights. A test over 30,000 values checks the mean
against the running recursion. The rows in this report are from the run after that change.

## Speed fixes

A first run showed calls that were many times slower than pandas. Each was traced to its cause and fixed in the library, with a test; the
rows in this report are from the run after the fixes. @@REF[speed] lists the ratio (PlussMic time over pandas time) before and after. The "before" ratios are
those of the first run, on an Apple M1 Pro laptop with 10 cores; the "after" ratios are from this run, on the node described above, so each ratio is
PlussMic against pandas on the same machine.

@@TABLE[speed] Performance: calls that were slower than pandas, before and after the fixes
{speed_table(rows)}

The causes were these. The ratios quoted inside the descriptions of the fixes, here and in the family sections above, were measured on the Apple M1 Pro
during the work and tell what each fix did there; the tables of this report are from the cluster node.

Counting the true cells of a Bool column (`any`, `all`, `count`, `nnull` and the other counts of flags) first copied the whole column into a bit
vector and then counted it. The count now reads the cells where they are, and `any` and `all` stop at the first cell that decides the answer.

The per-feature reductions of a table (`sum`, `mean`, `min`, `max`, `std`, `var`, `prod`) packed every feature into one 2-D matrix and a second matrix of
flags, then reduced along the strided axis. Each feature is now reduced as it is, and a feature without missing cells is not masked at all.

Alignment of a row mask to the cases of a table compared the case labels as text, one row at a time, for every `filter`, `mask` and `put` that was
given a Shelf. Labels that are numbers are now compared as numbers in one pass (this was 450 of the 461 milliseconds of a table `filter`). A table
`filter` also found the positions of the true cells once for each feature; they are now found once.

`DataFrame::slice` gathered the rows through an index vector; it now copies one block per feature. `Shelf::shift` built an index vector and a
bit vector of the same length; it now moves one block and adds a block of missing cells. `percentiles` ordered the values once for every point; it
now orders them once. `put` and `mask` read the flags cell by cell; they now combine them as columns, and skip the validity work when no cell is missing.

Grouping was the slowest family. The groups were found through a hash map of lists keyed by a text hash of every row; the sizes of the groups were counted again for
every reduction; and each reduction first selected the ids and values of the rows kept. The groups of an integer or Bool key are now found in a flat table keyed by
the value itself, read at the key's own width. A run of rows that repeats its keys is cut into pieces that find their groups side by side
(`pluss::tils::parfor`) and are merged in row order, so groups keep the order of their first appearance. The sizes come from the factorization, the
rows of each group are ordered by a counting sort that the pieces share, and `sum`, `mean`, `min`, `max`, `std` and `var` read the group of each row and skip a
missing cell in place, each piece filling a partial result that is merged at the end. The aggregations of one call run side by side when
`pluss::mic::fan_out_worth` says they pay.

A second pass went through the calls that were still more than twice as slow as pandas. Counting distinct values, duplicates and frequencies keyed every cell
by its printed text; they now key it by its value (floats by bit pattern with every NaN as one, integers, Bool, instants, text by its bytes, a missing cell as a
group of its own), through the same flat table the group-by uses, and a table of several features refines one code per feature. This also separates a missing
cell from the text "NULL". `min`, `max` and `median` of a column with missing cells read the observed cells in place instead of selecting them first
(`nth_element` for the median); the per-feature reductions of a table do the same and run the features side by side. The NaN and infinity tests of a table
work one column at a time instead of packing a matrix, and `filter` returns the table unchanged when every case is kept. `top` and `bottom` select the n
rows instead of ordering the whole column, `csmin` and `csmax` find the extreme in one pass, and `ts().diff` subtracts in one pass over a column of doubles.
The text operations that map each cell on its own (`lower`, `upper`, `casefold`, `strip`, regex tests, counts, matches, `chars`) run in runs of rows side by side;
`lower`, `upper` and `casefold` skip the Unicode tables for a cell of plain ASCII, `count` searches the cell where it is, and `chars` cuts each cell by byte
positions instead of building a token for every character.

A third pass took the calls that were still more than twice as slow. The groups of a single key with missing cells that are kept were found by the general row
comparison; the rows with a key are now grouped as a plain key and the missing cells join one group put where their first row falls. `ndistinct` per group
codes each value once and counts each (group, value) pair in a flat table instead of a hash set. A table `transform` runs its columns side by side and reads the
group of each row straight when no value is missing. Kendall's tau compared every pair of cells; it now orders the cells and counts the inversions, so the number
of steps grows as n log n instead of n squared. `percentiles` and `describe` find the order statistics the points need by selection instead of ordering the
whole column, `top` and `bottom` of a table do the same on the key column, `ffill` and `bfill` of a column move the bytes of a cell where they are, `any` and `all`
of a table of flags scan each feature until a cell decides the answer, and a floating column raised to a scalar uses the scalar kernel.

A fourth pass took the 30 calls that were still more than twice as slow. Dropping NaN, infinite or missing cells read the flags where they are and gathered the
kept cells directly (`take` copies cell bytes by position, with the validity mask the same way) instead of copying the flags into a list of booleans first;
`count` of a column or a table counts the observed cells where their flags are, without copying the observed cells; `csmin` and `csmax` down the cases of a
table scan each numeric feature once for the row of its extreme; the covariance of a table and the correlation of two columns read each pair of cells in two
passes where they are (the pairs of a table side by side) instead of packing a matrix and multiplying it; and an adjusted exponentially weighted mean is one
pass of the recursion over the cells instead of building powers of the decay for every position.

A fifth pass took the 14 calls that were still more than twice as slow. The dot product of two columns is summed in blocks with four running totals, the
blocks side by side; a grouped `transform` broadcasts the group values (and their validity) with one `take` of cell bytes instead of a loop over rows;
`mode` finds each distinct value once in a flat table of the bits of the value and orders only the distinct values; `rank` sorts (value, row) pairs
instead of a stable sort of row numbers behind a comparison through the values; a rolling sum or mean of a column builds the prefix sums in one pass; `dropnull`
over cases adds the validity flags of the features case by case; and `corr_with` of two tables no longer builds the text of a million case labels when the
two sets of labels hold the same numbers. The finishing steps shared by a Shelf and a DataFrame (covariance, Pearson correlation, the number of observed cells,
the row of an extreme cell) are written once, on the Shelf side, and the DataFrame calls them per feature. All 497 comparisons still agree.

The window family (shifts, returns, rolling, expanding and exponential windows) came in with its own findings. A moving sum, mean, variance or deviation
was a difference of two prefix sums over the whole column, which loses digits when the values are large and sit close together: the sum and the
variance differed from pandas by up to 5e-8 (relative), above the tolerance of 1e-8. They are now one pass that adds the cell entering the window and
removes the cell leaving it, with a running compensation, and they agree. A moving or growing minimum and maximum keep a queue of the candidate cells
(a growing maximum had been a pass over every window, quadratic in the length). `lag`, `lead`, `returns` and `log_returns` are one pass over the cells
instead of building shifted copies, and an exponentially weighted mean without adjustment, which lost every cell after a NaN, now carries the mean past it
as pandas does. An adjusted exponential variance and deviation are one pass of four running sums. The library's own `movsum`, `movvar`, `movmin` and
`movmax` were tried first and take about 70 to 135 ms for a million cells, more than these passes and with no missing-cell handling, so the passes stay.
All 531 comparisons agree.

A sixth pass took the seven calls that were still more than twice as slow. The regex test `has` (case-insensitive) searched the cells one after another and
copied every cell into a new string first; it now searches each cell where it lies and runs runs of rows side by side, and the regex test of a Note
(`regex().search`) stops at the first accepted match and no longer copies the cell. `extract` matched the cells one after another and built its
columns by appending; each row now writes its own cells and runs of rows go side by side. The engine itself is the standard regular-expression engine,
and a plain loop of it on one thread takes about 190 ms for these 200,000 cells, so the calls that stay near pandas (`count`, `replace` and `split` with
a regex) are bound by that engine, which a different engine would have to replace. The earlier suspect `isnat` needed no change: on the cluster node it takes 0.8 to 0.9 times the pandas time.

A seventh pass took the shifts. A shifted column was slow for two reasons. The loop that copied the values and set the flags in one go ran four times
slower whenever the new column and the flags landed at addresses a page apart (the processor then treats a store and a later load as the same
address), which made the call take 0.5 ms or 2 ms depending on where the memory happened to be. It is now a block copy of the values followed by the
flags of each block, read while the block is still in the cache, and the difference of two cells is a subtraction loop followed by a flag loop in the
same way. The second reason was in the table calls: each column was made on another thread, and a column made on another thread is freed on the calling
thread, so the library never reused its buffer and every call paid for fresh memory. The columns of a table are now made one after another, and a table
costs the sum of its columns (a column of `lag` takes 0.3 ms, a table of two takes 0.56 ms). All 531 comparisons still agree.

@@REF[famspeed] counts, for each family, the calls that PlussMic does faster than pandas, within twice and more than twice as slow on the cluster node. The
node is a 64-core x86 machine and the first fixes were made on a 10-core arm laptop, so calls that were within twice of pandas there can be slower here:
the element-wise maths (`exp`, `pow` and their kin) and the reductions that read a few cells (`any`, `all`) are the clearest cases. Where a call is bound by
what it does, the cause is known: the regex calls `count`, `replace` and `split` are bound by the standard regular-expression engine, and `lag` and `lead` of a
table make each column and its flags where pandas shifts the table as one block. The other calls above twice pandas on the node have not been traced to a cause yet.

@@TABLE[famspeed] Performance: calls faster than pandas, within twice and more than twice as slow, by family
{family_speed_table(rows)}

The reshape family came in with three slow calls. `stack` took 367 ms: giving each long row its case and feature as a label read the cell of every level
through a lookup by name for each row and wrote each number through a text stream; the levels are now looked up once, the rows are written side by side,
and a number is written with one formatted print (the same text), which brought it to about 13 ms. The key of every pivot row and column was built with
the output engine, which sets up its options for each cell; it is now written directly, and the pivot table and the pivot of 10,000 rows lost about a
third of their time. `stack` still costs several times pandas, because pandas concatenates the columns and builds no labels, while PlussMic writes a label
for each of the 400,000 long rows; the pivot calls are also slower than pandas because their row and column keys are built as text.
`transpose` and `lengthen` and the contingency table are faster than pandas, and all 11 reshape comparisons agree.

The merge family came in with the slow joins: `unify` built a text key for every row of both tables and looked each up in a map of strings. It now gives every
key an id in one flat table (a number key is one 64-bit word, a negative zero and every NaN share a word), lists the rows of each id once, and writes the
result from those lists; text, time and missing keys keep the text path. `join`, `combine` and `update` took 8 to 30 times pandas because two tables with
equal case labels still built and matched the label text; they now see that the labels are equal and skip the matching, and `put` writes the chosen cells
in one pass and keeps the labels. After the changes all 19 merge calls agree; their ratios are in the tables of that family.

The labels family found one defect and one quadratic call. Sorting by the levels of a structured case axis ordered the joined text, so the level value 10
came before 2; it now orders each level by its own type (a test covers it). `has` with a Shelf of values was or-ed once per value and took 40 s; the values
now go into one flat table and each label is looked up once (about 4 ms). `find`, the label sets (`unite`, `intersect`, `diff`, `symdiff`) and `align` use
the same ids instead of text, and `monotonic` scans the cells directly. The frame `align` finds the pairing of the new labels with the old once and applies it to every column, as pandas reindexes all its blocks with one indexer,
and `freq` orders pairs of two numbers before it writes the text of the labels it keeps. These calls stay slower than pandas and agree on every
comparison: the sets build the result Shelf with a take and an append; `freq` writes the text of every distinct label (a label is text in PlussMic, and a
number in the pandas index); the frame `align` rebuilds every column. `duplicated` and the groups of whole-number cells look each value up in an array indexed by the value when the values lie in a range not much wider than the number of rows (the order of the groups is still the order of first appearance), which brought `duplicated` to the speed of pandas. Sorting by several whole-number case levels sorts one combined key once instead of once per level, and taking cells of a text column copies the chosen texts once into the new column. The case-label calls that stay slower are listed with their ratios in the tables of that family and are not hidden.

The SQL family runs nine statements (select with a filter, an expression, an order and a limit; whole-table and grouped aggregates with `HAVING`; `DISTINCT`;
an inner and a left join with a second source) and all agree. PlussMic is faster than writing the table into SQLite from pandas in all nine (the tables of that family give the ratios), because most of
the pandas time is `to_sql`; the comparison says nothing about the SQLite engine itself, which both sides share.

## Reproduce

```bash
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family core --rows {meta['rows']} --repeats {meta['repeats']}
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family elementwise --rows {meta['rows']} --repeats {meta['repeats']}
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family reductions --rows {meta['rows']} --repeats {meta['repeats']}
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family text --rows {meta['rows']} --repeats {meta['repeats']}
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family calendar --rows {meta['rows']} --repeats {meta['repeats']}
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family missing --rows {meta['rows']} --repeats {meta['repeats']}
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family group --rows {meta['rows']} --repeats {meta['repeats']}
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family sort --rows {meta['rows']} --repeats {meta['repeats']}
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family window --rows {meta['rows']} --repeats {meta['repeats']}
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family reshape --rows {meta['rows']} --repeats {meta['repeats']}
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family merge --rows {meta['rows']} --repeats {meta['repeats']}
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family labels --rows {meta['rows']} --repeats {meta['repeats']}
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family sql --rows {meta['rows']} --repeats {meta['repeats']}
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family ts --rows {meta['rows']} --repeats {meta['repeats']}
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family access --rows {meta['rows']} --repeats {meta['repeats']}
env -u PLUSS_DEPS python3 PlussMic/benchmarks/pandas_parity/run.py --family io --rows {meta['rows']} --repeats {meta['repeats']}
python3 PlussMic/benchmarks/pandas_parity/report.py
```

`run.py` writes the inputs, builds and runs `bench.cpp` with `pluss`, times the pandas calls, compares the results and adds them to
`results.json`; each `--family` replaces only its own rows. `report.py` turns that file into this page and into `PANDAS_PARITY_COVERAGE.md`. The raw
numbers of the run in this report are in [`pandas_parity/results.json`](../../PlussMic/benchmarks/pandas_parity/results.json).
"""
    with open(args.out, "w") as f:
        f.write(number_tables(text))
    print("wrote", args.out)


if __name__ == "__main__":
    main()
