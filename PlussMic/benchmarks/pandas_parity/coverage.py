"""Which pandas call each public PlussMic method is compared with, or why there is none.

Each block is a family. A line reads `method: pandas call` for a method that has a pandas counterpart, or
`method: - reason` for one that has none. `{o}` stands for `s` (a pandas Series, for Shelf) or `df` (a pandas DataFrame,
for DataFrame). The page names follow PlussMic/docs/sphinx/api/<directory>/<method>.md, so every public method is listed once.
`report.py` reads this file, looks each method up in results.json (by `methods` in each result row) and states one of:
agrees, differs, or not yet compared; a method with a reason is not comparable.
"""

# Methods that Shelf and DataFrame share, with the same meaning. {o} is the pandas object.
SHARED = """
abs: {o}.abs()
add: {o}.add(x)
sub: {o}.sub(x)
mul: {o}.mul(x)
div: {o}.div(x)
truediv: {o}.truediv(x)
floordiv: {o}.floordiv(x)
mod: {o}.mod(x)
pow: {o}.pow(x)
radd: {o}.radd(x)
rsub: {o}.rsub(x)
rmul: {o}.rmul(x)
rdiv: {o}.rdiv(x)
rtruediv: {o}.rtruediv(x)
rfloordiv: {o}.rfloordiv(x)
rmod: {o}.rmod(x)
rpow: {o}.rpow(x)
eq: {o}.eq(x)
ne: {o}.ne(x)
lt: {o}.lt(x)
le: {o}.le(x)
gt: {o}.gt(x)
ge: {o}.ge(x)
compare: {o}.ne(x)
land: {o} & other
lor: {o} | other
lxor: {o} ^ other
rand: other & {o}
ror: other | {o}
rxor: other ^ {o}
exp: np.exp({o})
log: np.log({o})
clip: {o}.clip(lo, hi)
round: {o}.round(d)
sum: {o}.sum()
mean: {o}.mean()
std: {o}.std()
var: {o}.var()
min: {o}.min()
max: {o}.max()
median: {o}.median()
prod: {o}.prod()
skew: {o}.skew()
kurtosis: {o}.kurt()
se: {o}.sem()
count: {o}.count()
ndistinct: {o}.nunique()
mode: {o}.mode()
csmax: {o}.idxmax()
csmin: {o}.idxmin()
all: {o}.all()
any: {o}.any()
cumsum: {o}.cumsum()
cumprod: {o}.cumprod()
cummax: {o}.cummax()
cummin: {o}.cummin()
scan: - the engine behind cumsum, cumprod, cummax and cummin, which are compared one by one
percentiles: {o}.quantile([0.25, 0.5, 0.75])
describe: {o}.describe()
rank: {o}.rank()
shift: {o}.shift(1)
interp: {o}.interpolate()
ffill: {o}.ffill()
bfill: {o}.bfill()
fillnull: {o}.fillna(0.0)
fillnull_: {o}.fillna(0.0) assigned back, the in-place form
dropnull: {o}.dropna()
isnull: {o}.isna()
notnull: {o}.notna()
isnan: np.isnan({o})
notnan: ~np.isnan({o})
isinf: np.isinf({o})
notinf: ~np.isinf({o})
isposinf: np.isposinf({o})
isneginf: np.isneginf({o})
invalid: {o}.isna() | np.isinf({o})
fillnan: {o}.where(~np.isnan({o}), v)
fillinf: {o}.where(~np.isinf({o}), v)
fillposinf: {o}.where(~np.isposinf({o}), v)
fillneginf: {o}.where(~np.isneginf({o}), v)
fillinvalid: {o}.where(~({o}.isna() | np.isinf({o})), v)
dropnan: rows kept where ~np.isnan({o})
dropinf: rows kept where ~np.isinf({o})
dropposinf: rows kept where ~np.isposinf({o})
dropneginf: rows kept where ~np.isneginf({o})
dropinvalid: rows kept where neither missing nor infinite
replace: {o}.replace(a, b)
filter: {o}[mask]
where: {o}[mask]
mask: {o}.mask(m)
put: {o}.mask(m, value)
duplicated: {o}.duplicated()
repeated: {o}.duplicated(keep=False)
drop_duplicates: {o}.drop_duplicates()
head: {o}.head(n)
tail: {o}.tail(n)
slice: {o}.iloc[a:b]
view: {o}.iloc[a:b]
take: {o}.take(idx)
top: {o}.nlargest(n)
bottom: {o}.nsmallest(n)
arrange: {o}.sort_values()
bucketize: pd.cut({o}, bins)
astype: {o}.astype(t)
freq: {o}.value_counts()
tally: {o}.value_counts()
ndistinct: {o}.nunique()
corr: {o}.corr()
covar: {o}.cov()
corr_with: {o}.corrwith(other)
matmul: {o}.dot(other)
sample: - random draw; two generators give different draws, so values are not comparable (the count and membership are checked in the tests)
shuffle: - random permutation, same reason as sample
reshuffle: - random permutation, same reason as sample
flow: - applies a user function once to the whole object; pandas pipe is the same idea but there is no value to compare
fold: - applies a user function once to the whole object, like flow
map: {o}.map(fn)
transform: {o}.transform(fn)
select: np.select(conditions, choices)
align: {o}.align(other)
combine: {o}.combine_first(other)
update: {o}.update(other)
equals: {o}.equals(other)
copy: {o}.copy()
rename: {o}.rename(...)
rename_: {o}.rename(...) assigned back, the in-place form
shape: ~ {o}.shape
defined: - whether the handle owns data; pandas objects always do
to_string: - the text layout of a table differs by design; pandas prints its own format
info: - prints a summary to a stream, the layout differs by design
info_string: - the summary as text, the layout differs by design
show: - prints the rendered table, the layout differs by design
title: - a display title; pandas has none
title_: - a display title; pandas has none
plot: - drawing, not a value
kindelize: - conversion to another PlussMic type
scribbelize: - conversion to another PlussMic type
nt: - entry to the text accessor, compared under its own methods
tl: - entry to the calendar accessor, compared under its own methods
ts: - entry to the time-series accessor, compared under its own methods
cast: - entry to the cast accessor, compared under its own methods
group: - entry to the group accessor, compared under its own methods
sort: - entry to the sort accessor, compared under its own methods
label: - entry to the label accessor, compared under its own methods
"""

# Methods only on Shelf (one column).
SHELF = """
append: pd.concat([s, other])
as_duration: - exposes the stored payload, no counterpart
as_note: - exposes the stored payload, no counterpart
as_series: - exposes the stored payload, no counterpart
as_timeline: - exposes the stored payload, no counterpart
between: s.between(a, b)
bounded: - window with per-row bounds given by a function; pandas has no equivalent
casefold: s.str.casefold()
chars: s.str.slice(a, b, c)
distinct: s.drop_duplicates()
dtype: ~ s.dtype
encode: - base64 and hex text encodings; pandas str.encode gives bytes, not the same text
ends: s.str.endswith(x)
extract: s.str.extract(p)
fullmatch: s.str.fullmatch(p)
framerize: s.to_frame()
has: s.isin([v])
indicate: s.str.get_dummies(sep)
isfinite: np.isfinite(s)
kind: - the stored payload kind; pandas has dtypes
length: s.str.len()
lower: s.str.lower()
lstrip: s.str.lstrip()
matches: s.str.match(p)
name: ~ s.name
named: - whether a name is attached; pandas keeps None for no name
ncases: ~ len(s)
nnan: np.isnan(s).sum()
nneginf: np.isneginf(s).sum()
nnull: s.isna().sum()
nposinf: np.isposinf(s).sum()
normalize: s.str.normalize("NFC")
pad: s.str.pad(w)
partition: s.str.partition(sep)
ptype: - the payload family name; pandas has dtype
rstrip: s.str.rstrip()
size: ~ s.size
split: s.str.split(sep, expand=True)
starts: s.str.startswith(x)
strip: s.str.strip()
titlecase: s.str.title()
to_string: - the text layout of a column differs by design; pandas prints its own format
unname: ~ s.rename(None)
upper: s.str.upper()
value: - wraps the shelf as a scalar holder; no counterpart
weigh: s.rolling(n).apply(weighted mean)
window: s.rolling(n).agg(op)
"""

# Methods only on DataFrame.
FRAME = """
aggregate: df.agg(spec)
arrange: df.sort_values(by)
assign: df.assign(...)
astype: df.astype(t)
case_study: - entry to the case accessor, compared under its own methods
contingency: pd.crosstab(a, b)
conform: df.reindex(columns=other.columns)
count_kinds: - counts missing, NaN and infinite cells per column; pandas has isna().sum() for missing only
dropnull: df.dropna()
drop: df.drop(columns=names)
dtypes: ~ df.dtypes
encode: pd.get_dummies(df[col])
extend: pd.concat([df, other])
factor: pd.factorize(df[col])
feataxis: - entry to the feature-name accessor, compared under its own methods
features: ~ df.columns
get: df.get(col)
has: df.isin([v])
height: ~ len(df)
insert: df.insert(i, name, values)
join: df.join(other, rsuffix="_right")
labels: - entry to the label accessor, compared under its own methods
lengthen: df.melt(id_vars=ids)
length: ~ df.size
load: pd.read_csv(path)
load_csv: pd.read_csv(path)
load_excel: - pandas reads Excel through a separate package (openpyxl) that is not installed on the test machine, so the pair was not run
load_json: pd.read_json(path)
load_parquet: - pandas reads Parquet through a separate package (pyarrow) that is not installed on the test machine, so the pair was not run
load_txt: pd.read_csv(path, sep=...)
match: df.align(other)
matrix: df.to_numpy()
ncases: ~ len(df)
nfeatures: ~ df.shape[1]
observe: - a record card of text (type and value of each feature) for reading; pandas has no such card
pivot: df.pivot(index=a, columns=b, values=v)
pivot_table: df.pivot_table(index=a, columns=b, values=v, aggfunc=f)
place: - moves a column next to another column; pandas has insert and reindex but no single call
plot3d: - drawing, not a value
ptypes: - payload family per column; pandas has dtypes
put_: df.loc[mask, col] = value
query: df.query(expr)
reorder: df.reindex(columns=names)
save_as: df.to_csv(path)
save_csv: df.to_csv(path)
save_excel: - pandas writes Excel through a separate package (openpyxl) that is not installed on the test machine, so the pair was not run
save_json: df.to_json(path)
save_parquet: - pandas writes Parquet through a separate package (pyarrow) that is not installed on the test machine, so the pair was not run
save_txt: df.to_csv(path, sep=...)
set: df[name] = values
set_: df[name] = values
shownull: - shows the rows or columns that hold missing cells; pandas needs isna().any() and a selection
sql: - runs SQL on the frame; pandas needs a separate SQL engine
stack: df.stack()
transpose: df.T
unify: df.merge(other, left_on=a, right_on=b, how=h)
unsqueeze: - wraps the frame in an Atlas, a PlussMic type
unstack: df.unstack(level)
unite: pd.concat([df, other], axis=1)
width: ~ df.shape[1]
zoom: df.iloc[r0:r1, c0:c1]
split: - random train and test split; the draw differs between generators
"""

# Accessor families: the directory under api/ and the pandas object each one is compared with.
NOTE = """
casefold: o.str.casefold()
chars: o.str.slice(a, b, c)
count: o.str.count(p)
encode: - base64 and hex text encodings; pandas str.encode gives bytes, not the same text
ends: o.str.endswith(x)
extract: o.str.extract(p)
findall: o.str.findall(p)
fullmatch: o.str.fullmatch(p)
has: o.str.contains(p)
indicate: o.str.get_dummies(sep)
length: o.str.len()
lower: o.str.lower()
lstrip: o.str.lstrip()
matches: o.str.match(p)
normalize: o.str.normalize(form)
pad: o.str.pad(w)
partition: o.str.partition(sep)
replace: o.str.replace(a, b)
rstrip: o.str.rstrip()
split: o.str.split(sep, expand=True)
starts: o.str.startswith(x)
strip: o.str.strip()
titlecase: o.str.title()
upper: o.str.upper()
"""

TIMELINE = """
ceil: o.dt.ceil(f)
date: o.dt.normalize()
day: o.dt.day
epoch: o.astype("int64")
floor: o.dt.floor(f)
fmt: o.dt.strftime(f)
hour: o.dt.hour
isnat: o.isna()
iso: o.dt.isocalendar()
leap: o.dt.is_leap_year
localize: o.dt.tz_localize(z)
minute: o.dt.minute
month: o.dt.month
month_end: o.dt.is_month_end
month_name: o.dt.month_name()
month_start: o.dt.is_month_start
period: o.dt.to_period(f)
quarter: o.dt.quarter
round: o.dt.round(f)
second: o.dt.second
shift: o + pd.Timedelta(d)
span: o.max() - o.min()
time: o.dt.time
tz: o.dt.tz_convert(z)
utc: o.dt.tz_convert("UTC")
valid: o.notna()
week: o.dt.isocalendar().week
weekday: o.dt.weekday
weekday_name: o.dt.day_name()
weekend: o.dt.weekday >= 5
year: o.dt.year
yearday: o.dt.dayofyear
"""

TS = """
add: o1.add(o2)
sub: o1.sub(o2)
mul: o1.mul(o2)
div: o1.div(o2)
eq: o1.eq(o2)
ne: o1.ne(o2)
lt: o1.lt(o2)
le: o1.le(o2)
gt: o1.gt(o2)
ge: o1.ge(o2)
align_to: o.reindex(target, method=m)
asfreq: o.asfreq(f)
bounded: - window with per-row bounds given by a function; pandas has no equivalent
calendar: - builds year, month, day, hour and weekday columns from the axis in one call; pandas gives each with .dt
diff: o.diff()
ewm: o.ewm(alpha=a).mean()
expanding: o.expanding().mean()
fill_gaps: o.asfreq(f).ffill()
grouped: - time-series operations inside groups; pandas does this with groupby plus rolling
insert_gaps: o.asfreq(f)
lag: o.shift(k)
lag_block: - several lags as columns in one call; pandas needs shift in a loop
lead: o.shift(-k)
log_returns: np.log(o).diff()
resample: o.resample(f).agg(op)
returns: o.pct_change()
rolling: o.rolling(n).mean()
rolling_block: - several windows and statistics as columns in one call; pandas needs rolling in a loop
sort: o.sort_index()
timed: - runs a function on the series with its axis attached; no counterpart
weigh: o.rolling(n).apply(weighted mean)
window: o.rolling(n).agg(op)
zscore_rolling: (o - o.rolling(n).mean()) / o.rolling(n).std()
"""

TS_RESAMPLE = """
asfreq: o.resample(f).asfreq()
bfill: o.resample(f).bfill()
count: o.resample(f).count()
ffill: o.resample(f).ffill()
first: o.resample(f).first()
last: o.resample(f).last()
max: o.resample(f).max()
mean: o.resample(f).mean()
min: o.resample(f).min()
nearest: o.resample(f).nearest()
sum: o.resample(f).sum()
"""

TS_WINDOW = """
count: o.rolling(w).count()
max: o.rolling(w).max()
mean: o.rolling(w).mean()
min: o.rolling(w).min()
sum: o.rolling(w).sum()
"""

GROUP = """
agg: o.groupby(k).agg(spec)
by: o.groupby(k)
count: o.groupby(k).count()
filter: o.groupby(k).filter(fn)
max: o.groupby(k).max()
mean: o.groupby(k).mean()
median: o.groupby(k).median()
min: o.groupby(k).min()
mode: o.groupby(k).agg(lambda x: x.mode())
mode_ties: o.groupby(k).agg(lambda x: x.mode())
ndistinct: o.groupby(k).nunique()
std: o.groupby(k).std()
sum: o.groupby(k).sum()
transform: o.groupby(k).transform(fn)
var: o.groupby(k).var()
yield: - returns the grouped result as a frame; pandas returns it from each aggregation
"""

SORT = """
asc: o.sort_values(ascending=True)
by: o.sort_values(by)
desc: o.sort_values(ascending=False)
done: - ends the sort plan and returns the result; pandas sorts in one call
head: o.sort_values(by).head(n)
nulls_first: o.sort_values(na_position="first")
nulls_last: o.sort_values(na_position="last")
order: o.sort_values(by, ascending=list)
tail: o.sort_values(by).tail(n)
then: o.sort_values([a, b])
within: o.groupby(k).apply(sort)
yield: - ends the sort plan and returns the result; pandas sorts in one call
"""

LABEL = """
align: o.align(other)
codes: o.index.factorize()[0]
depth: ~ o.index.nlevels
diff: o.index.difference(other)
distinct: o.index.unique()
drop: o.drop(labels)
duplicated: o.index.duplicated()
fillnull: o.index.fillna(v)
find: o.index.get_loc(label)
freq: o.index.value_counts()
has: o.index.isin(labels)
intersect: o.index.intersection(other)
isnull: o.index.isna()
levels: o.index.levels
map: o.index.map(fn)
monotonic: o.index.is_monotonic_increasing
names: ~ o.index.names
notnull: o.index.notna()
order: o.index.argsort()
part: o.index.get_level_values(i)
pos: o.index.get_indexer(labels)
range: - the labels between two bounds; pandas selects with .loc[a:b]
rename: o.rename(index=map)
repeated: o.index.duplicated(keep=False)
reset: o.reset_index(drop=True)
set: o.set_axis(labels)
slice: o.loc[a:b]
sort: o.sort_index()
swap: o.swaplevel()
symdiff: o.index.symmetric_difference(other)
take: o.take(idx)
unite: o.index.union(other)
values: o.index.values
"""

CAST = """
duration: pd.to_timedelta(o)
note: o.astype(str)
series: pd.to_numeric(o)
timeline: pd.to_datetime(o)
"""

CONTINGENCY = """
condition: - restricts the table to cells that meet a condition; pandas selects on the crosstab result
dims: ~ ct.index.names + ct.columns.names
facet: - splits a table by one dimension into slices; pandas selects with .xs
freq: pd.crosstab(a, b)
marginalize: pd.crosstab(a, b, margins=True)
ndim: ~ ct.ndim
shape: ~ ct.shape
share: pd.crosstab(a, b, normalize=True)
slice: ct.loc[...]
to_array: ct.to_numpy()
to_frame: ct.reset_index()
"""

FEATAXIS = """
duration: df.select_dtypes("timedelta")
like: df.filter(like=text)
match: df.filter(regex=pattern)
note: df.select_dtypes("object")
prefix: df.add_prefix(p)
series: df.select_dtypes(["integer", "floating"])
suffix: df.add_suffix(p)
timeline: df.select_dtypes("datetime")
"""

CASE = """
at: df.at[label, col]
labels: df.index
pick: df.loc[labels]
slice: df.iloc[a:b]
span: - the first and last case label; pandas takes index[0] and index[-1]
take: df.take(idx)
where: df.where(mask)
"""

SQL = """
execute: - runs a SQL statement on the frame; pandas has no SQL of its own
prepare: - prepares a SQL statement with parameters; pandas has no SQL of its own
"""

# (family name shown in the report, api directory, class label, which block, pandas object for {o}/o)
FAMILIES = [
    ("Shelf", "shelf", "Shelf", ("SHARED", "SHELF"), "s"),
    ("DataFrame", "dataframe", "DataFrame", ("SHARED", "FRAME"), "df"),
    ("Shelf text", "shelf-note", "ShelfNoteAccessor", ("NOTE",), "s"),
    ("DataFrame text", "dataframe-note", "DataFrameNoteAccessor", ("NOTE",), "df"),
    ("Shelf calendar", "shelf-timeline", "ShelfTimelineAccessor", ("TIMELINE",), "s"),
    ("DataFrame calendar", "dataframe-timeline", "DataFrameTimelineAccessor", ("TIMELINE",), "df"),
    ("Shelf time series", "shelf-ts", "TimeSeriesAccessor", ("TS",), "s"),
    ("DataFrame time series", "dataframe-ts", "DataFrameTsAccessor", ("TS",), "df"),
    ("DataFrame resample", "dataframe-ts-resample", "DataFrameTsResampler", ("TS_RESAMPLE",), "df"),
    ("DataFrame window", "dataframe-ts-window", "DataFrameTsWindowAccessor", ("TS_WINDOW",), "df"),
    ("Shelf group", "shelf-group", "ShelfGroupBuilder", ("GROUP",), "s"),
    ("DataFrame group", "dataframe-group", "DataFrameGroupBuilder", ("GROUP",), "df"),
    ("Shelf sort", "shelf-sort", "ShelfSortBuilder", ("SORT",), "s"),
    ("DataFrame sort", "dataframe-sort", "DataFrameSortBuilder", ("SORT",), "df"),
    ("Shelf labels", "shelf-label", "ShelfLabelAccessor", ("LABEL",), "s"),
    ("DataFrame labels", "dataframe-label", "DataFrameLabelAccessor", ("LABEL",), "df"),
    ("Shelf cast", "shelf-cast", "ShelfCastAccessor", ("CAST",), "s"),
    ("DataFrame cast", "dataframe-cast", "DataFrameCastAccessor", ("CAST",), "df"),
    ("DataFrame contingency", "dataframe-contingency", "ContingencyTable", ("CONTINGENCY",), "df"),
    ("DataFrame column selection", "dataframe-feataxis", "DataFrameFeatureAxisAccessor", ("FEATAXIS",), "df"),
    ("DataFrame case selection", "dataframe-case-study", "DataFrameCaseStudyAccessor", ("CASE",), "df"),
    ("DataFrame SQL", "dataframe-sql", "DataFrameSqlAccessor", ("SQL",), "df"),
    ("DataFrame prepared SQL", "dataframe-sql-prepared", "DataFrameSqlPrepared", ("SQL",), "df"),
]

# The reason that marks a method with a pandas counterpart that only returns a value the object already holds (a count, a name, a type):
# the two answers are the same stored number, and timing a read of it measures the clock, so it is listed and not timed.
STORED = "stored value"

BLOCKS = {name: value for name, value in globals().items() if name.isupper() and isinstance(value, str)}


def tidy(call, obj):
    return call.replace("{o}", obj).replace("o.", obj + ".").replace("o1.", obj + "1.").replace("o2.", obj + "2.")


def parse(block, obj):
    """Returns {method: (pandas call or None, reason or None)} for one block of lines."""
    out = {}
    for line in block.strip().splitlines():
        name, _, rest = line.partition(": ")
        rest = rest.strip()
        if rest.startswith("- "):
            out[name] = (None, rest[2:])
        elif rest.startswith("~ "):
            out[name] = (tidy(rest[2:], obj), STORED)
        else:
            out[name] = (tidy(rest, obj), None)
    return out


def table():
    """Returns [(family, directory, class label, method, pandas call or None, reason or None)] for every page in the api folders."""
    import os
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "docs", "sphinx", "api")
    rows = []
    for family, directory, label, names, obj in FAMILIES:
        merged = {}
        for n in names:
            merged.update(parse(BLOCKS[n], obj))
        pages = sorted(f[:-3] for f in os.listdir(os.path.join(root, directory)) if f.endswith(".md"))
        for method in pages:
            call, reason = merged.get(method, (None, "UNMAPPED"))
            rows.append((family, directory, label, method, call, reason))
    return rows


if __name__ == "__main__":
    rows = table()
    missing = [r for r in rows if r[5] == "UNMAPPED"]
    comparable = [r for r in rows if r[4]]
    print(len(rows), "methods;", len(comparable), "with a pandas counterpart;", len(rows) - len(comparable) - len(missing),
          "without one;", len(missing), "unmapped")
    for r in missing:
        print("  unmapped:", r[1], r[3])
