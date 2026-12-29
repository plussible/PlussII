# Method coverage of the pandas comparison

Every public `Shelf` and `DataFrame` method (and the methods of their accessors) with the pandas call it is compared with, or the
reason there is none. This file is written by `report.py`; the statuses come from `results.json`.

A call that differs from pandas is not automatically a defect. The Verdict column says which it is: *agrees*; *by design* (the library
answers differently on purpose, or has no counterpart); *pandas quirk* (pandas is the odd one, with the evidence); *defect* (fixed, with a test);
or *unresolved* (not yet compared, or a difference nobody has judged).

| Family | Method | pandas call | Status | Verdict | Calls that cover it |
| --- | --- | --- | --- | --- | --- |
| Shelf | `abs` | `s.abs()` | compared, agrees | agrees | `abs`, `abs plain` |
| Shelf | `acos` | UNMAPPED | no pandas equivalent | by design: no counterpart |  |
| Shelf | `add` | `s.add(x)` | compared, agrees | agrees | `add`, `add scalar`, `add shelf` |
| Shelf | `align` | `s.align(other)` | compared, agrees | agrees | `align labels` |
| Shelf | `all` | `s.all()` | compared, agrees | agrees | `all mixed`, `all true` |
| Shelf | `any` | `s.any()` | compared, agrees | agrees | `any mixed`, `any false` |
| Shelf | `append` | `pd.concat([s, other])` | compared, agrees | agrees | `append plain` |
| Shelf | `arrange` | `s.sort_values()` | compared, agrees | agrees | `sort`, `arrange plain`, `arrange descending`, `arrange ties`, `arrange ties_descending`, `arrange nulls_last`, `arrange nulls_first`, `arrange descending_nulls_last`, `arrange descending_nulls_first`, `arrange text`, `arrange text_descending` |
| Shelf | `as_duration` | exposes the stored payload, no counterpart | no pandas equivalent | by design: no counterpart |  |
| Shelf | `as_note` | exposes the stored payload, no counterpart | no pandas equivalent | by design: no counterpart |  |
| Shelf | `as_series` | exposes the stored payload, no counterpart | no pandas equivalent | by design: no counterpart |  |
| Shelf | `as_timeline` | exposes the stored payload, no counterpart | no pandas equivalent | by design: no counterpart |  |
| Shelf | `asin` | UNMAPPED | no pandas equivalent | by design: no counterpart |  |
| Shelf | `astype` | `s.astype(t)` | compared, agrees | agrees | `astype float32`, `astype float64` |
| Shelf | `atan` | UNMAPPED | no pandas equivalent | by design: no counterpart |  |
| Shelf | `between` | `s.between(a, b)` | compared, agrees | agrees | `between open`, `between closed` |
| Shelf | `bfill` | `s.bfill()` | compared, agrees | agrees | `bfill plain`, `bfill limit`, `bfill run`, `bfill run_limit` |
| Shelf | `bottom` | `s.nsmallest(n)` | compared, agrees | agrees | `bottom plain` |
| Shelf | `bounded` | window with per-row bounds given by a function; pandas has no equivalent | no pandas equivalent | by design: no counterpart |  |
| Shelf | `bucketize` | `pd.cut(s, bins)` | compared, agrees | agrees | `bucketize bins` |
| Shelf | `casefold` | `s.str.casefold()` | compared, agrees | agrees | `direct_casefold plain` |
| Shelf | `cast` | entry to the cast accessor, compared under its own methods | no pandas equivalent | by design: no counterpart |  |
| Shelf | `ceil` | UNMAPPED | no pandas equivalent | by design: no counterpart |  |
| Shelf | `chars` | `s.str.slice(a, b, c)` | compared, agrees | agrees | `direct_chars window` |
| Shelf | `clip` | `s.clip(lo, hi)` | compared, agrees | agrees | `clip`, `clip plain` |
| Shelf | `compare` | `s.ne(x)` | compared, agrees | agrees | `compare scalar` |
| Shelf | `corr` | `s.corr()` | compared, agrees | agrees | `corr`, `corr spearman`, `corr kendall` |
| Shelf | `corr_with` | `s.corrwith(other)` | compared, agrees | agrees | `corr_with pearson` |
| Shelf | `cos` | UNMAPPED | no pandas equivalent | by design: no counterpart |  |
| Shelf | `cosh` | UNMAPPED | no pandas equivalent | by design: no counterpart |  |
| Shelf | `count` | `s.count()` | compared, agrees | agrees | `count values`, `count bool` |
| Shelf | `covar` | `s.cov()` | compared, agrees | agrees | `covar ddof1`, `covar ddof0` |
| Shelf | `csmax` | `s.idxmax()` | compared, agrees | agrees | `csmax plain` |
| Shelf | `csmin` | `s.idxmin()` | compared, agrees | agrees | `csmin plain` |
| Shelf | `cummax` | `s.cummax()` | compared, agrees | agrees | `cummax plain`, `cummax keepnull` |
| Shelf | `cummin` | `s.cummin()` | compared, agrees | agrees | `cummin plain` |
| Shelf | `cumprod` | `s.cumprod()` | compared, agrees | agrees | `cumprod plain` |
| Shelf | `cumsum` | `s.cumsum()` | compared, agrees | agrees | `cumsum`, `cumsum keepnull` |
| Shelf | `defined` | whether the handle owns data; pandas objects always do | no pandas equivalent | by design: no counterpart |  |
| Shelf | `describe` | `s.describe()` | compared, agrees | agrees | `describe plain` |
| Shelf | `distinct` | `s.drop_duplicates()` | compared, agrees | agrees | `distinct plain` |
| Shelf | `div` | `s.div(x)` | compared, agrees | agrees | `div scalar`, `div shelf` |
| Shelf | `dropinf` | `rows kept where ~np.isinf(s)` | compared, agrees | agrees | `dropinf plain` |
| Shelf | `dropinvalid` | `rows kept where neither missing nor infinite` | compared, agrees | agrees | `dropinvalid plain` |
| Shelf | `dropnan` | `rows kept where ~np.isnan(s)` | compared, agrees | agrees | `dropnan plain` |
| Shelf | `dropneginf` | `rows kept where ~np.isneginf(s)` | compared, agrees | agrees | `dropneginf plain` |
| Shelf | `dropnull` | `s.dropna()` | compared, agrees | agrees | `dropna` |
| Shelf | `dropposinf` | `rows kept where ~np.isposinf(s)` | compared, agrees | agrees | `dropposinf plain` |
| Shelf | `dtype` | `s.dtype` | stored value, not timed | agrees by definition: both return the value the object already holds; not timed |  |
| Shelf | `duplicated` | `s.duplicated()` | compared, agrees | agrees | `duplicated first`, `duplicated last` |
| Shelf | `encode` | base64 and hex text encodings; pandas str.encode gives bytes, not the same text | no pandas equivalent | by design: no counterpart |  |
| Shelf | `ends` | `s.str.endswith(x)` | compared, agrees | agrees | `direct_ends plain` |
| Shelf | `eq` | `s.eq(x)` | compared, agrees | agrees; by design, a missing input stays missing where pandas answers false | `eq scalar`, `eq shelf`, `eq missing` |
| Shelf | `exp` | `np.exp(s)` | compared, agrees | agrees | `exp plain` |
| Shelf | `expm1` | UNMAPPED | no pandas equivalent | by design: no counterpart |  |
| Shelf | `extract` | `s.str.extract(p)` | compared, agrees | agrees | `direct_extract plain` |
| Shelf | `ffill` | `s.ffill()` | compared, agrees | agrees | `ffill plain`, `ffill limit`, `ffill run`, `ffill run_limit` |
| Shelf | `fillinf` | `s.where(~np.isinf(s), v)` | compared, agrees | agrees | `fillinf plain` |
| Shelf | `fillinvalid` | `s.where(~(s.isna() | np.isinf(s)), v)` | compared, agrees | agrees | `fillinvalid plain` |
| Shelf | `fillnan` | `s.where(~np.isnan(s), v)` | compared, agrees | agrees | `fillnan plain` |
| Shelf | `fillneginf` | `s.where(~np.isneginf(s), v)` | compared, agrees | agrees | `fillneginf plain` |
| Shelf | `fillnull` | `s.fillna(0.0)` | compared, agrees | agrees | `fillna` |
| Shelf | `fillnull_` | `s.fillna(0.0) assigned back, the in-place form` | compared, agrees | agrees | `fillnull _zero` |
| Shelf | `fillposinf` | `s.where(~np.isposinf(s), v)` | compared, agrees | agrees | `fillposinf plain` |
| Shelf | `filter` | `s[mask]` | compared, agrees | agrees | `filter` |
| Shelf | `floor` | UNMAPPED | no pandas equivalent | by design: no counterpart |  |
| Shelf | `floordiv` | `s.floordiv(x)` | compared, agrees | agrees | `floordiv scalar`, `floordiv shelf` |
| Shelf | `flow` | applies a user function once to the whole object; pandas pipe is the same idea but there is no value to compare | no pandas equivalent | by design: no counterpart |  |
| Shelf | `fold` | applies a user function once to the whole object, like flow | no pandas equivalent | by design: no counterpart |  |
| Shelf | `framerize` | `s.to_frame()` | compared, agrees | agrees | `framerize plain` |
| Shelf | `freq` | `s.value_counts()` | compared, agrees | agrees | `freq plain` |
| Shelf | `fullmatch` | `s.str.fullmatch(p)` | compared, agrees | agrees | `direct_fullmatch plain` |
| Shelf | `ge` | `s.ge(x)` | compared, agrees | agrees | `ge scalar`, `ge shelf` |
| Shelf | `group` | entry to the group accessor, compared under its own methods | no pandas equivalent | by design: no counterpart |  |
| Shelf | `gt` | `s.gt(x)` | compared, agrees | agrees | `gt scalar`, `gt shelf` |
| Shelf | `has` | `s.isin([v])` | compared, agrees | agrees | `has value`, `has values`, `has text` |
| Shelf | `head` | `s.head(n)` | compared, agrees | agrees | `head plain` |
| Shelf | `indicate` | `s.str.get_dummies(sep)` | compared, agrees | agrees | `direct_indicate plain` |
| Shelf | `info` | prints a summary to a stream, the layout differs by design | no pandas equivalent | by design: no counterpart |  |
| Shelf | `info_string` | the summary as text, the layout differs by design | no pandas equivalent | by design: no counterpart |  |
| Shelf | `interp` | `s.interpolate()` | compared, agrees | agrees | `interp plain`, `interp limit`, `interp run`, `interp run_limit` |
| Shelf | `invalid` | `s.isna() | np.isinf(s)` | compared, agrees | agrees | `invalid plain` |
| Shelf | `isfinite` | `np.isfinite(s)` | compared, agrees | agrees | `isfinite plain` |
| Shelf | `isinf` | `np.isinf(s)` | compared, agrees | agrees | `isinf plain` |
| Shelf | `isnan` | `np.isnan(s)` | compared, agrees | agrees | `isnan plain` |
| Shelf | `isneginf` | `np.isneginf(s)` | compared, agrees | agrees | `isneginf plain` |
| Shelf | `isnull` | `s.isna()` | compared, agrees | agrees | `isnull plain` |
| Shelf | `isposinf` | `np.isposinf(s)` | compared, agrees | agrees | `isposinf plain` |
| Shelf | `kind` | the stored payload kind; pandas has dtypes | no pandas equivalent | by design: no counterpart |  |
| Shelf | `kindelize` | conversion to another PlussMic type | no pandas equivalent | by design: no counterpart |  |
| Shelf | `kurtosis` | `s.kurt()` | compared, agrees | agrees | `kurtosis plain` |
| Shelf | `label` | entry to the label accessor, compared under its own methods | no pandas equivalent | by design: no counterpart |  |
| Shelf | `land` | `s & other` | compared, agrees | agrees | `land shelf` |
| Shelf | `le` | `s.le(x)` | compared, agrees | agrees | `le scalar`, `le shelf` |
| Shelf | `length` | `s.str.len()` | compared, agrees | agrees | `length text` |
| Shelf | `log` | `np.log(s)` | compared, agrees | agrees | `log plain` |
| Shelf | `log10` | UNMAPPED | no pandas equivalent | by design: no counterpart |  |
| Shelf | `log1p` | UNMAPPED | no pandas equivalent | by design: no counterpart |  |
| Shelf | `log2` | UNMAPPED | no pandas equivalent | by design: no counterpart |  |
| Shelf | `lor` | `s | other` | compared, agrees | agrees | `lor shelf` |
| Shelf | `lower` | `s.str.lower()` | compared, agrees | agrees | `direct_lower plain` |
| Shelf | `lstrip` | `s.str.lstrip()` | compared, agrees | agrees | `direct_lstrip plain` |
| Shelf | `lt` | `s.lt(x)` | compared, agrees | agrees; by design, a missing input stays missing where pandas answers false | `lt scalar`, `lt shelf`, `lt missing` |
| Shelf | `lxor` | `s ^ other` | compared, agrees | agrees | `lxor shelf` |
| Shelf | `map` | `s.map(fn)` | compared, agrees | agrees | `map cells` |
| Shelf | `matches` | `s.str.match(p)` | compared, agrees | agrees | `direct_matches search` |
| Shelf | `matmul` | `s.dot(other)` | compared, agrees | agrees | `matmul plain` |
| Shelf | `max` | `s.max()` | compared, agrees | agrees | `max` |
| Shelf | `mean` | `s.mean()` | compared, agrees | agrees | `mean` |
| Shelf | `median` | `s.median()` | compared, agrees | agrees | `median` |
| Shelf | `min` | `s.min()` | compared, agrees | agrees | `min` |
| Shelf | `mod` | `s.mod(x)` | compared, agrees | agrees | `mod scalar`, `mod shelf` |
| Shelf | `mode` | `s.mode()` | compared, agrees | agrees | `mode tied`, `mode single` |
| Shelf | `mul` | `s.mul(x)` | compared, agrees | agrees | `mul_scalar`, `mul scalar`, `mul shelf` |
| Shelf | `name` | `s.name` | stored value, not timed | agrees by definition: both return the value the object already holds; not timed |  |
| Shelf | `named` | whether a name is attached; pandas keeps None for no name | no pandas equivalent | by design: no counterpart |  |
| Shelf | `ncases` | `len(s)` | stored value, not timed | agrees by definition: both return the value the object already holds; not timed |  |
| Shelf | `ndistinct` | `s.nunique()` | compared, agrees | agrees | `nunique`, `ndistinct dropnull`, `ndistinct keepnull` |
| Shelf | `ne` | `s.ne(x)` | compared, agrees | agrees; by design, a missing input stays missing where pandas answers false | `ne scalar`, `ne shelf`, `ne missing` |
| Shelf | `nnan` | `np.isnan(s).sum()` | compared, agrees | agrees | `nnan plain` |
| Shelf | `nneginf` | `np.isneginf(s).sum()` | compared, agrees | agrees | `nneginf plain` |
| Shelf | `nnull` | `s.isna().sum()` | compared, agrees | agrees | `nnull plain` |
| Shelf | `normalize` | `s.str.normalize("NFC")` | compared, differs | unresolved: a difference with no verdict yet | `direct_normalize nfd` |
| Shelf | `notinf` | `~np.isinf(s)` | compared, agrees | agrees | `notinf plain` |
| Shelf | `notnan` | `~np.isnan(s)` | compared, agrees | agrees | `notnan plain` |
| Shelf | `notnull` | `s.notna()` | compared, agrees | agrees | `notnull plain` |
| Shelf | `nposinf` | `np.isposinf(s).sum()` | compared, agrees | agrees | `nposinf plain` |
| Shelf | `nt` | entry to the text accessor, compared under its own methods | no pandas equivalent | by design: no counterpart |  |
| Shelf | `pad` | `s.str.pad(w)` | compared, agrees | agrees | `direct_pad left` |
| Shelf | `partition` | `s.str.partition(sep)` | compared, agrees | agrees | `direct_partition plain` |
| Shelf | `percentiles` | `s.quantile([0.25, 0.5, 0.75])` | compared, agrees | agrees | `quantile`, `percentiles five` |
| Shelf | `plot` | drawing, not a value | no pandas equivalent | by design: no counterpart |  |
| Shelf | `pow` | `s.pow(x)` | compared, agrees | agrees | `pow scalar`, `pow shelf` |
| Shelf | `prod` | `s.prod()` | compared, agrees | agrees | `prod plain` |
| Shelf | `ptype` | the payload family name; pandas has dtype | no pandas equivalent | by design: no counterpart |  |
| Shelf | `put` | `s.mask(m, value)` | compared, agrees | agrees | `put shelf`, `put scalar`, `put null` |
| Shelf | `radd` | `s.radd(x)` | compared, agrees | agrees | `radd scalar` |
| Shelf | `rand` | `other & s` | compared, agrees | agrees | `rand shelf` |
| Shelf | `rank` | `s.rank()` | compared, agrees | agrees | `rank`, `rank lowest`, `rank highest`, `rank first`, `rank dense`, `rank descending`, `rank percentage`, `rank nulls_top`, `rank nulls_bottom` |
| Shelf | `rdiv` | `s.rdiv(x)` | compared, agrees | agrees | `rdiv scalar` |
| Shelf | `repeated` | `s.duplicated(keep=False)` | compared, agrees | agrees | `repeated plain` |
| Shelf | `replace` | `s.replace(a, b)` | compared, agrees | agrees | `replace number` |
| Shelf | `rfloordiv` | `s.rfloordiv(x)` | compared, agrees | agrees | `rfloordiv scalar` |
| Shelf | `rmod` | `s.rmod(x)` | compared, agrees | agrees | `rmod scalar` |
| Shelf | `rmul` | `s.rmul(x)` | compared, agrees | agrees | `rmul scalar` |
| Shelf | `ror` | `other | s` | compared, agrees | agrees | `ror shelf` |
| Shelf | `round` | `s.round(d)` | compared, agrees | agrees | `round zero`, `round two`, `round negative` |
| Shelf | `rpow` | `s.rpow(x)` | compared, agrees | agrees | `rpow scalar` |
| Shelf | `rstrip` | `s.str.rstrip()` | compared, agrees | agrees | `direct_rstrip plain` |
| Shelf | `rsub` | `s.rsub(x)` | compared, agrees | agrees | `rsub scalar` |
| Shelf | `rtruediv` | `s.rtruediv(x)` | compared, agrees | agrees | `rtruediv scalar` |
| Shelf | `rxor` | `other ^ s` | compared, agrees | agrees | `rxor shelf` |
| Shelf | `sample` | random draw; two generators give different draws, so values are not comparable (the count and membership are checked in the tests) | no pandas equivalent | by design: no counterpart |  |
| Shelf | `scan` | the engine behind cumsum, cumprod, cummax and cummin, which are compared one by one | no pandas equivalent | by design: no counterpart |  |
| Shelf | `scribbelize` | conversion to another PlussMic type | no pandas equivalent | by design: no counterpart |  |
| Shelf | `se` | `s.sem()` | compared, agrees | agrees | `se mean` |
| Shelf | `select` | `np.select(conditions, choices)` | compared, agrees | agrees | `select conditions` |
| Shelf | `shape` | `s.shape` | stored value, not timed | agrees by definition: both return the value the object already holds; not timed |  |
| Shelf | `shift` | `s.shift(1)` | compared, agrees | agrees | `shift` |
| Shelf | `shuffle` | random permutation, same reason as sample | no pandas equivalent | by design: no counterpart |  |
| Shelf | `sign` | UNMAPPED | no pandas equivalent | by design: no counterpart |  |
| Shelf | `sin` | UNMAPPED | no pandas equivalent | by design: no counterpart |  |
| Shelf | `sinh` | UNMAPPED | no pandas equivalent | by design: no counterpart |  |
| Shelf | `size` | `s.size` | stored value, not timed | agrees by definition: both return the value the object already holds; not timed |  |
| Shelf | `skew` | `s.skew()` | compared, agrees | agrees | `skew plain` |
| Shelf | `slice` | `s.iloc[a:b]` | compared, agrees | agrees | `slice plain` |
| Shelf | `sort` | entry to the sort accessor, compared under its own methods | no pandas equivalent | by design: no counterpart |  |
| Shelf | `split` | `s.str.split(sep, expand=True)` | compared, agrees | agrees | `direct_split delimiter` |
| Shelf | `sqrt` | UNMAPPED | no pandas equivalent | by design: no counterpart |  |
| Shelf | `starts` | `s.str.startswith(x)` | compared, agrees | agrees | `direct_starts plain` |
| Shelf | `std` | `s.std()` | compared, agrees | agrees | `std`, `std population`, `std ddof2` |
| Shelf | `strip` | `s.str.strip()` | compared, agrees | agrees | `direct_strip plain` |
| Shelf | `sub` | `s.sub(x)` | compared, agrees | agrees | `sub scalar`, `sub shelf` |
| Shelf | `sum` | `s.sum()` | compared, agrees | agrees | `sum` |
| Shelf | `tail` | `s.tail(n)` | compared, agrees | agrees | `tail plain` |
| Shelf | `take` | `s.take(idx)` | compared, agrees | agrees | `take plain` |
| Shelf | `tan` | UNMAPPED | no pandas equivalent | by design: no counterpart |  |
| Shelf | `tanh` | UNMAPPED | no pandas equivalent | by design: no counterpart |  |
| Shelf | `titlecase` | `s.str.title()` | compared, agrees | agrees | `direct_titlecase plain` |
| Shelf | `tl` | entry to the calendar accessor, compared under its own methods | no pandas equivalent | by design: no counterpart |  |
| Shelf | `to_string` | the text layout of a column differs by design; pandas prints its own format | no pandas equivalent | by design: no counterpart |  |
| Shelf | `top` | `s.nlargest(n)` | compared, agrees | agrees | `top plain` |
| Shelf | `transform` | `s.transform(fn)` | compared, agrees | agrees | `transform column`, `transform cells` |
| Shelf | `truediv` | `s.truediv(x)` | compared, agrees | agrees | `truediv scalar`, `truediv shelf` |
| Shelf | `trunc` | UNMAPPED | no pandas equivalent | by design: no counterpart |  |
| Shelf | `ts` | entry to the time-series accessor, compared under its own methods | no pandas equivalent | by design: no counterpart |  |
| Shelf | `unname` | `s.rename(None)` | stored value, not timed | agrees by definition: both return the value the object already holds; not timed |  |
| Shelf | `upper` | `s.str.upper()` | compared, agrees | agrees | `direct_upper plain` |
| Shelf | `value` | wraps the shelf as a scalar holder; no counterpart | no pandas equivalent | by design: no counterpart |  |
| Shelf | `var` | `s.var()` | compared, agrees | agrees | `var`, `var population`, `var ddof2` |
| Shelf | `view` | `s.iloc[a:b]` | compared, agrees | agrees | `view plain` |
| Shelf | `weigh` | `s.rolling(n).apply(weighted mean)` | compared, agrees | agrees | `weigh trailing` |
| Shelf | `window` | `s.rolling(n).agg(op)` | compared, agrees | agrees | `window sum`, `window mean`, `window min`, `window max` |
| DataFrame | `abs` | `df.abs()` | compared, agrees | agrees | `abs plain` |
| DataFrame | `add` | `df.add(x)` | compared, agrees | agrees | `add scalar`, `add frame` |
| DataFrame | `aggregate` | `df.agg(spec)` | compared, agrees | agrees | `aggregate three` |
| DataFrame | `align` | `df.align(other)` | compared, agrees | agrees | `align labels` |
| DataFrame | `all` | `df.all()` | compared, agrees | agrees | `all true` |
| DataFrame | `any` | `df.any()` | compared, agrees | agrees | `any mixed` |
| DataFrame | `append` | UNMAPPED | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `arrange` | `df.sort_values(by)` | compared, agrees | agrees | `arrange frame`, `arrange frame_two`, `arrange frame_specs`, `arrange frame_nulls_first` |
| DataFrame | `assign` | `df.assign(...)` | compared, agrees | agrees | `assign column` |
| DataFrame | `astype` | `df.astype(t)` | compared, agrees | agrees | `astype float32` |
| DataFrame | `bfill` | `df.bfill()` | compared, agrees | agrees | `bfill plain`, `bfill limit` |
| DataFrame | `bottom` | `df.nsmallest(n)` | compared, agrees | agrees | `bottom plain` |
| DataFrame | `bucketize` | `pd.cut(df, bins)` | compared, agrees | agrees | `bucketize bins` |
| DataFrame | `case_study` | entry to the case accessor, compared under its own methods | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `cast` | entry to the cast accessor, compared under its own methods | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `clip` | `df.clip(lo, hi)` | compared, agrees | agrees | `clip plain` |
| DataFrame | `combine` | `df.combine_first(other)` | compared, agrees | agrees | `combine features`, `combine update`, `combine update_fill` |
| DataFrame | `compare` | `df.ne(x)` | compared, agrees | agrees; by design, a missing input stays missing where pandas answers false | `compare scalar` |
| DataFrame | `conform` | `df.reindex(columns=other.columns)` | compared, agrees | agrees | `conform reference` |
| DataFrame | `contingency` | `pd.crosstab(a, b)` | compared, agrees | agrees | `contingency plain` |
| DataFrame | `copy` | `df.copy()` | compared, agrees | agrees | `copy plain` |
| DataFrame | `corr` | `df.corr()` | compared, agrees | agrees | `corr` |
| DataFrame | `corr_with` | `df.corrwith(other)` | compared, agrees | agrees | `corr_with pearson` |
| DataFrame | `count` | `df.count()` | compared, agrees | agrees | `count cases`, `count features` |
| DataFrame | `count_kinds` | counts missing, NaN and infinite cells per column; pandas has isna().sum() for missing only | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `covar` | `df.cov()` | compared, agrees | agrees | `covar ddof1`, `covar complete` |
| DataFrame | `csmax` | `df.idxmax()` | compared, agrees | agrees | `csmax cases` |
| DataFrame | `csmin` | `df.idxmin()` | compared, agrees | agrees | `csmin cases` |
| DataFrame | `cummax` | `df.cummax()` | compared, agrees | agrees | `cummax plain` |
| DataFrame | `cummin` | `df.cummin()` | compared, agrees | agrees | `cummin plain` |
| DataFrame | `cumprod` | `df.cumprod()` | compared, agrees | agrees | `cumprod plain` |
| DataFrame | `cumsum` | `df.cumsum()` | compared, agrees | agrees | `cumsum`, `cumsum keepnull` |
| DataFrame | `defined` | whether the handle owns data; pandas objects always do | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `describe` | `df.describe()` | compared, agrees | agrees | `describe plain` |
| DataFrame | `div` | `df.div(x)` | compared, agrees | agrees | `div scalar`, `div frame` |
| DataFrame | `drop` | `df.drop(columns=names)` | compared, agrees | agrees | `drop two` |
| DataFrame | `drop_duplicates` | `df.drop_duplicates()` | compared, agrees | agrees | `drop_duplicates`, `drop_duplicates first`, `drop_duplicates last` |
| DataFrame | `dropinf` | `rows kept where ~np.isinf(df)` | compared, agrees | agrees | `dropinf any` |
| DataFrame | `dropinvalid` | `rows kept where neither missing nor infinite` | compared, agrees | agrees | `dropinvalid any` |
| DataFrame | `dropnan` | `rows kept where ~np.isnan(df)` | compared, agrees | agrees | `dropnan any`, `dropnan all` |
| DataFrame | `dropneginf` | `rows kept where ~np.isneginf(df)` | compared, agrees | agrees | `dropneginf any` |
| DataFrame | `dropnull` | `df.dropna()` | compared, agrees | agrees | `dropna`, `dropnull all`, `dropnull threshold`, `dropnull subset` |
| DataFrame | `dropposinf` | `rows kept where ~np.isposinf(df)` | compared, agrees | agrees | `dropposinf any` |
| DataFrame | `dtypes` | `df.dtypes` | stored value, not timed | agrees by definition: both return the value the object already holds; not timed |  |
| DataFrame | `duplicated` | `df.duplicated()` | compared, agrees | agrees | `duplicated first`, `duplicated last` |
| DataFrame | `encode` | `pd.get_dummies(df[col])` | compared, agrees | agrees | `encode onehot`, `encode ordinal` |
| DataFrame | `eq` | `df.eq(x)` | compared, agrees | agrees; by design, a missing input stays missing where pandas answers false | `eq scalar` |
| DataFrame | `equals` | `df.equals(other)` | compared, agrees | agrees | `equals same`, `equals different` |
| DataFrame | `exp` | `np.exp(df)` | compared, agrees | agrees | `exp plain` |
| DataFrame | `extend` | `pd.concat([df, other])` | compared, agrees | agrees | `extend unite`, `extend common`, `extend keep_left`, `extend keep_right`, `extend fresh_cases` |
| DataFrame | `factor` | `pd.factorize(df[col])` | compared, agrees | agrees | `factor city` |
| DataFrame | `feataxis` | entry to the feature-name accessor, compared under its own methods | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `features` | `df.columns` | stored value, not timed | agrees by definition: both return the value the object already holds; not timed |  |
| DataFrame | `ffill` | `df.ffill()` | compared, agrees | agrees | `ffill plain`, `ffill limit` |
| DataFrame | `fillinf` | `df.where(~np.isinf(df), v)` | compared, agrees | agrees | `fillinf plain` |
| DataFrame | `fillinvalid` | `df.where(~(df.isna() | np.isinf(df)), v)` | compared, agrees | agrees | `fillinvalid plain` |
| DataFrame | `fillnan` | `df.where(~np.isnan(df), v)` | compared, agrees | agrees | `fillnan plain` |
| DataFrame | `fillneginf` | `df.where(~np.isneginf(df), v)` | compared, agrees | agrees | `fillneginf plain` |
| DataFrame | `fillnull` | `df.fillna(0.0)` | compared, agrees | agrees | `fillna`, `fillnull features` |
| DataFrame | `fillnull_` | `df.fillna(0.0) assigned back, the in-place form` | compared, agrees | agrees | `fillnull _zero` |
| DataFrame | `fillposinf` | `df.where(~np.isposinf(df), v)` | compared, agrees | agrees | `fillposinf plain` |
| DataFrame | `filter` | `df[mask]` | compared, agrees | agrees | `filter` |
| DataFrame | `floordiv` | `df.floordiv(x)` | compared, agrees | agrees | `floordiv scalar` |
| DataFrame | `flow` | applies a user function once to the whole object; pandas pipe is the same idea but there is no value to compare | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `fold` | applies a user function once to the whole object, like flow | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `freq` | `df.value_counts()` | compared, agrees | agrees | `freq plain` |
| DataFrame | `ge` | `df.ge(x)` | compared, agrees | agrees; by design, a missing input stays missing where pandas answers false | `ge scalar` |
| DataFrame | `get` | `df.get(col)` | compared, agrees | agrees | `get column` |
| DataFrame | `group` | entry to the group accessor, compared under its own methods | no pandas equivalent | by design: no counterpart | `group_sum` |
| DataFrame | `gt` | `df.gt(x)` | compared, agrees | agrees; by design, a missing input stays missing where pandas answers false | `gt scalar`, `gt nonstrict` |
| DataFrame | `has` | `df.isin([v])` | compared, agrees | agrees; by design, a missing input stays missing where pandas answers false | `has number`, `has text` |
| DataFrame | `head` | `df.head(n)` | compared, agrees | agrees | `head plain` |
| DataFrame | `height` | `len(df)` | stored value, not timed | agrees by definition: both return the value the object already holds; not timed |  |
| DataFrame | `info` | prints a summary to a stream, the layout differs by design | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `info_string` | the summary as text, the layout differs by design | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `insert` | `df.insert(i, name, values)` | compared, agrees | agrees | `insert column` |
| DataFrame | `interp` | `df.interpolate()` | compared, agrees | agrees | `interp plain`, `interp limit` |
| DataFrame | `invalid` | `df.isna() | np.isinf(df)` | compared, agrees | agrees | `invalid plain` |
| DataFrame | `isinf` | `np.isinf(df)` | compared, agrees | agrees | `isinf plain` |
| DataFrame | `isnan` | `np.isnan(df)` | compared, agrees | agrees | `isnan plain` |
| DataFrame | `isneginf` | `np.isneginf(df)` | compared, agrees | agrees | `isneginf plain` |
| DataFrame | `isnull` | `df.isna()` | compared, agrees | agrees | `isnull plain` |
| DataFrame | `isposinf` | `np.isposinf(df)` | compared, agrees | agrees | `isposinf plain` |
| DataFrame | `join` | `df.join(other, rsuffix="_right")` | compared, agrees | agrees | `join plain` |
| DataFrame | `kindelize` | conversion to another PlussMic type | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `kurtosis` | `df.kurt()` | compared, agrees | agrees | `kurtosis cases` |
| DataFrame | `labels` | entry to the label accessor, compared under its own methods | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `land` | `df & other` | compared, agrees | agrees; by design, a missing input stays missing where pandas answers false | `land frame` |
| DataFrame | `le` | `df.le(x)` | compared, agrees | agrees; by design, a missing input stays missing where pandas answers false | `le scalar` |
| DataFrame | `length` | `df.size` | stored value, not timed | agrees by definition: both return the value the object already holds; not timed |  |
| DataFrame | `lengthen` | `df.melt(id_vars=ids)` | compared, agrees | agrees | `lengthen plain` |
| DataFrame | `load` | `pd.read_csv(path)` | compared, agrees | agrees | `load csv` |
| DataFrame | `load_csv` | `pd.read_csv(path)` | compared, agrees | agrees | `load_csv plain` |
| DataFrame | `load_excel` | pandas reads Excel through a separate package (openpyxl) that is not installed on the test machine, so the pair was not run | not yet compared | unresolved: not compared, pandas reads Excel through a separate package (openpyxl) that is not installed on the test machine, so the pair was not run |  |
| DataFrame | `load_json` | `pd.read_json(path)` | compared, agrees | agrees | `load_json records` |
| DataFrame | `load_parquet` | pandas reads Parquet through a separate package (pyarrow) that is not installed on the test machine, so the pair was not run | not yet compared | unresolved: not compared, pandas reads Parquet through a separate package (pyarrow) that is not installed on the test machine, so the pair was not run |  |
| DataFrame | `load_txt` | `pd.read_csv(path, sep=...)` | compared, agrees | agrees | `load_txt tab` |
| DataFrame | `log` | `np.log(df)` | compared, agrees | agrees | `log plain` |
| DataFrame | `lor` | `df | other` | compared, agrees | agrees; by design, a missing input stays missing where pandas answers false | `lor frame` |
| DataFrame | `lt` | `df.lt(x)` | compared, agrees | agrees; by design, a missing input stays missing where pandas answers false | `lt scalar`, `lt nonstrict` |
| DataFrame | `lxor` | `df ^ other` | compared, agrees | agrees; by design, a missing input stays missing where pandas answers false | `lxor frame` |
| DataFrame | `map` | `df.map(fn)` | compared, agrees | agrees | `map cells` |
| DataFrame | `mask` | `df.mask(m)` | compared, agrees | agrees | `mask plain` |
| DataFrame | `match` | `df.align(other)` | compared, agrees | agrees | `match unite` |
| DataFrame | `matmul` | `df.dot(other)` | compared, agrees | agrees | `matmul plain` |
| DataFrame | `matrix` | `df.to_numpy()` | compared, agrees | agrees | `matrix floats` |
| DataFrame | `max` | `df.max()` | compared, agrees | agrees | `max cases`, `max features` |
| DataFrame | `mean` | `df.mean()` | compared, agrees | agrees | `mean`, `mean cases`, `mean features`, `mean keepnull` |
| DataFrame | `median` | `df.median()` | compared, agrees | agrees | `median cases`, `median features` |
| DataFrame | `min` | `df.min()` | compared, agrees | agrees | `min cases`, `min features` |
| DataFrame | `mod` | `df.mod(x)` | compared, agrees | agrees | `mod scalar` |
| DataFrame | `mode` | `df.mode()` | compared, agrees | agrees | `mode single` |
| DataFrame | `mul` | `df.mul(x)` | compared, agrees | agrees | `mul scalar`, `mul frame` |
| DataFrame | `ncases` | `len(df)` | stored value, not timed | agrees by definition: both return the value the object already holds; not timed |  |
| DataFrame | `ndistinct` | `df.nunique()` | compared, agrees | agrees | `ndistinct cases` |
| DataFrame | `ne` | `df.ne(x)` | compared, agrees | agrees; by design, a missing input stays missing where pandas answers false | `ne scalar` |
| DataFrame | `nfeatures` | `df.shape[1]` | stored value, not timed | agrees by definition: both return the value the object already holds; not timed |  |
| DataFrame | `notinf` | `~np.isinf(df)` | compared, agrees | agrees | `notinf plain` |
| DataFrame | `notnan` | `~np.isnan(df)` | compared, agrees | agrees | `notnan plain` |
| DataFrame | `notnull` | `df.notna()` | compared, agrees | agrees | `notnull plain` |
| DataFrame | `nt` | entry to the text accessor, compared under its own methods | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `observe` | a record card of text (type and value of each feature) for reading; pandas has no such card | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `percentiles` | `df.quantile([0.25, 0.5, 0.75])` | compared, agrees | agrees | `percentiles five` |
| DataFrame | `pivot` | `df.pivot(index=a, columns=b, values=v)` | compared, agrees | agrees | `pivot plain` |
| DataFrame | `pivot_table` | `df.pivot_table(index=a, columns=b, values=v, aggfunc=f)` | compared, agrees | agrees | `pivot_table sum`, `pivot_table mean`, `pivot_table count`, `pivot_table min`, `pivot_table max`, `pivot_table two_values` |
| DataFrame | `place` | moves a column next to another column; pandas has insert and reindex but no single call | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `plot` | drawing, not a value | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `plot3d` | drawing, not a value | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `pow` | `df.pow(x)` | compared, agrees | agrees | `pow scalar` |
| DataFrame | `prod` | `df.prod()` | compared, agrees | agrees | `prod cases`, `prod features` |
| DataFrame | `ptypes` | payload family per column; pandas has dtypes | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `put` | `df.mask(m, value)` | compared, agrees | agrees | `put shelf`, `put scalar` |
| DataFrame | `put_` | `df.loc[mask, col] = value` | compared, agrees | agrees | `put _mask` |
| DataFrame | `query` | `df.query(expr)` | compared, agrees | agrees | `query expression` |
| DataFrame | `radd` | `df.radd(x)` | compared, agrees | agrees | `radd scalar` |
| DataFrame | `rand` | `other & df` | compared, agrees | agrees; by design, a missing input stays missing where pandas answers false | `rand frame` |
| DataFrame | `rank` | `df.rank()` | compared, agrees | agrees | `rank`, `rank lowest`, `rank dense`, `rank descending`, `rank percentage`, `rank nulls_top` |
| DataFrame | `rdiv` | `df.rdiv(x)` | compared, agrees | agrees | `rdiv scalar` |
| DataFrame | `rename` | `df.rename(...)` | compared, agrees | agrees | `rename one` |
| DataFrame | `rename_` | `df.rename(...) assigned back, the in-place form` | compared, agrees | agrees | `rename _one` |
| DataFrame | `reorder` | `df.reindex(columns=names)` | compared, agrees | agrees | `reorder names` |
| DataFrame | `repeated` | `df.duplicated(keep=False)` | compared, agrees | agrees | `repeated plain` |
| DataFrame | `replace` | `df.replace(a, b)` | compared, agrees | agrees | `replace number` |
| DataFrame | `reshuffle` | random permutation, same reason as sample | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `rfloordiv` | `df.rfloordiv(x)` | compared, agrees | agrees | `rfloordiv scalar` |
| DataFrame | `rmod` | `df.rmod(x)` | compared, agrees | agrees | `rmod scalar` |
| DataFrame | `rmul` | `df.rmul(x)` | compared, agrees | agrees | `rmul scalar` |
| DataFrame | `ror` | `other | df` | compared, agrees | agrees; by design, a missing input stays missing where pandas answers false | `ror frame` |
| DataFrame | `round` | `df.round(d)` | compared, agrees | agrees | `round zero`, `round two` |
| DataFrame | `rpow` | `df.rpow(x)` | compared, agrees | agrees | `rpow scalar` |
| DataFrame | `rsub` | `df.rsub(x)` | compared, agrees | agrees | `rsub scalar` |
| DataFrame | `rtruediv` | `df.rtruediv(x)` | compared, agrees | agrees | `rtruediv scalar` |
| DataFrame | `rxor` | `other ^ df` | compared, agrees | agrees; by design, a missing input stays missing where pandas answers false | `rxor frame` |
| DataFrame | `sample` | random draw; two generators give different draws, so values are not comparable (the count and membership are checked in the tests) | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `save_as` | `df.to_csv(path)` | compared, agrees | agrees | `save_as csv` |
| DataFrame | `save_csv` | `df.to_csv(path)` | compared, agrees | agrees | `save_csv plain` |
| DataFrame | `save_excel` | pandas writes Excel through a separate package (openpyxl) that is not installed on the test machine, so the pair was not run | not yet compared | unresolved: not compared, pandas writes Excel through a separate package (openpyxl) that is not installed on the test machine, so the pair was not run |  |
| DataFrame | `save_json` | `df.to_json(path)` | compared, agrees | agrees | `save_json records` |
| DataFrame | `save_parquet` | pandas writes Parquet through a separate package (pyarrow) that is not installed on the test machine, so the pair was not run | not yet compared | unresolved: not compared, pandas writes Parquet through a separate package (pyarrow) that is not installed on the test machine, so the pair was not run |  |
| DataFrame | `save_txt` | `df.to_csv(path, sep=...)` | compared, agrees | agrees | `save_txt tab` |
| DataFrame | `scan` | the engine behind cumsum, cumprod, cummax and cummin, which are compared one by one | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `scribbelize` | conversion to another PlussMic type | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `se` | `df.sem()` | compared, agrees | agrees | `se cases`, `se features` |
| DataFrame | `select` | `np.select(conditions, choices)` | compared, agrees | agrees | `select conditions` |
| DataFrame | `set` | `df[name] = values` | compared, agrees | agrees | `set column` |
| DataFrame | `set_` | `df[name] = values` | compared, agrees | agrees | `set _column` |
| DataFrame | `shape` | `df.shape` | stored value, not timed | agrees by definition: both return the value the object already holds; not timed |  |
| DataFrame | `shift` | `df.shift(1)` | compared, agrees | agrees | `shift` |
| DataFrame | `show` | prints the rendered table, the layout differs by design | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `shownull` | shows the rows or columns that hold missing cells; pandas needs isna().any() and a selection | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `shuffle` | random permutation, same reason as sample | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `skew` | `df.skew()` | compared, agrees | agrees | `skew cases` |
| DataFrame | `slice` | `df.iloc[a:b]` | compared, agrees | agrees | `slice plain` |
| DataFrame | `sort` | entry to the sort accessor, compared under its own methods | no pandas equivalent | by design: no counterpart | `sort`, `sort plain`, `sort descending`, `sort ties`, `sort ties_descending`, `sort nulls_last`, `sort ascending`, `sort nulls_first`, `sort descending_nulls_first`, `sort two_keys`, `sort two_keys_descending`, `sort then`, `sort then_descending`, `sort head`, `sort tail`, `sort two_keys_head`, `sort text`, `sort text_descending` |
| DataFrame | `split` | random train and test split; the draw differs between generators | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `sql` | runs SQL on the frame; pandas needs a separate SQL engine | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `stack` | `df.stack()` | compared, agrees | agrees | `stack plain` |
| DataFrame | `std` | `df.std()` | compared, agrees | agrees | `std`, `std cases`, `std features`, `std ddof0` |
| DataFrame | `sub` | `df.sub(x)` | compared, agrees | agrees | `sub scalar`, `sub frame` |
| DataFrame | `sum` | `df.sum()` | compared, agrees | agrees | `sum`, `sum cases`, `sum features`, `sum keepnull` |
| DataFrame | `tail` | `df.tail(n)` | compared, agrees | agrees | `tail plain` |
| DataFrame | `take` | `df.take(idx)` | compared, agrees | agrees | `take plain` |
| DataFrame | `tally` | `df.value_counts()` | compared, agrees | agrees | `tally grp` |
| DataFrame | `title` | a display title; pandas has none | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `title_` | a display title; pandas has none | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `tl` | entry to the calendar accessor, compared under its own methods | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `to_string` | the text layout of a table differs by design; pandas prints its own format | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `top` | `df.nlargest(n)` | compared, agrees | agrees | `top plain` |
| DataFrame | `transform` | `df.transform(fn)` | compared, agrees | agrees | `transform clip` |
| DataFrame | `transpose` | `df.T` | compared, agrees | agrees | `transpose plain` |
| DataFrame | `truediv` | `df.truediv(x)` | compared, agrees | agrees | `truediv scalar` |
| DataFrame | `ts` | entry to the time-series accessor, compared under its own methods | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `unify` | `df.merge(other, left_on=a, right_on=b, how=h)` | compared, agrees | agrees | `merge`, `unify inner`, `unify left`, `unify right`, `unify outer`, `unify left_only`, `unify right_only`, `unify cross`, `unify two_keys`, `unify renamed_keys`, `unify repeated_keys` |
| DataFrame | `unsqueeze` | wraps the frame in an Atlas, a PlussMic type | no pandas equivalent | by design: no counterpart |  |
| DataFrame | `unstack` | `df.unstack(level)` | compared, agrees | agrees | `unstack term` |
| DataFrame | `update` | `df.update(other)` | compared, agrees | agrees | `update other` |
| DataFrame | `var` | `df.var()` | compared, agrees | agrees | `var cases`, `var features`, `var ddof0` |
| DataFrame | `view` | `df.iloc[a:b]` | compared, agrees | agrees | `view plain` |
| DataFrame | `where` | `df[mask]` | compared, agrees | agrees | `where mask` |
| DataFrame | `width` | `df.shape[1]` | stored value, not timed | agrees by definition: both return the value the object already holds; not timed |  |
| DataFrame | `zoom` | `df.iloc[r0:r1, c0:c1]` | compared, agrees | agrees | `zoom block` |
| Shelf text | `casefold` | `s.str.casefold()` | compared, agrees | agrees | `casefold plain` |
| Shelf text | `chars` | `s.str.slice(a, b, c)` | compared, agrees | agrees | `chars window`, `chars tail`, `chars step` |
| Shelf text | `count` | `s.str.count(p)` | compared, agrees | agrees | `count literal`, `count regex` |
| Shelf text | `encode` | base64 and hex text encodings; pandas str.encode gives bytes, not the same text | no pandas equivalent | by design: no counterpart | `encode base64` |
| Shelf text | `ends` | `s.str.endswith(x)` | compared, agrees | agrees | `ends plain` |
| Shelf text | `extract` | `s.str.extract(p)` | compared, agrees | agrees | `extract plain` |
| Shelf text | `findall` | `s.str.findall(p)` | compared, agrees | agrees | `findall plain` |
| Shelf text | `fullmatch` | `s.str.fullmatch(p)` | compared, agrees | agrees | `fullmatch plain` |
| Shelf text | `has` | `s.str.contains(p)` | compared, agrees | agrees | `has literal`, `has ignorecase`, `has regex` |
| Shelf text | `indicate` | `s.str.get_dummies(sep)` | compared, agrees | agrees | `indicate plain` |
| Shelf text | `length` | `s.str.len()` | compared, agrees | agrees | `length plain` |
| Shelf text | `lower` | `s.str.lower()` | compared, agrees | agrees | `lower plain` |
| Shelf text | `lstrip` | `s.str.lstrip()` | compared, agrees | agrees | `lstrip plain`, `lstrip chars` |
| Shelf text | `matches` | `s.str.match(p)` | compared, agrees | agrees | `matches search`, `matches full` |
| Shelf text | `normalize` | `s.str.normalize(form)` | compared, differs | unresolved: a difference with no verdict yet | `normalize nfc`, `normalize nfd`, `normalize nfkc`, `normalize nfkd` |
| Shelf text | `pad` | `s.str.pad(w)` | compared, agrees | agrees | `pad left`, `pad right`, `pad center` |
| Shelf text | `partition` | `s.str.partition(sep)` | compared, agrees | agrees | `partition plain` |
| Shelf text | `replace` | `s.str.replace(a, b)` | compared, agrees | agrees | `replace literal`, `replace regex` |
| Shelf text | `rstrip` | `s.str.rstrip()` | compared, agrees | agrees | `rstrip plain`, `rstrip chars` |
| Shelf text | `split` | `s.str.split(sep, expand=True)` | compared, agrees | agrees | `split delimiter`, `split limit`, `split regex` |
| Shelf text | `starts` | `s.str.startswith(x)` | compared, agrees | agrees | `starts plain` |
| Shelf text | `strip` | `s.str.strip()` | compared, agrees | agrees | `strip plain`, `strip chars` |
| Shelf text | `titlecase` | `s.str.title()` | compared, agrees | agrees | `titlecase plain` |
| Shelf text | `upper` | `s.str.upper()` | compared, agrees | agrees | `upper plain` |
| DataFrame text | `casefold` | `df.str.casefold()` | compared, differs | unresolved: a difference with no verdict yet | `casefold plain` |
| DataFrame text | `chars` | `df.str.slice(a, b, c)` | compared, agrees | agrees | `chars window` |
| DataFrame text | `count` | `df.str.count(p)` | compared, agrees | agrees | `count literal` |
| DataFrame text | `encode` | base64 and hex text encodings; pandas str.encode gives bytes, not the same text | no pandas equivalent | by design: no counterpart | `encode base64` |
| DataFrame text | `ends` | `df.str.endswith(x)` | compared, agrees | agrees | `ends plain` |
| DataFrame text | `extract` | `df.str.extract(p)` | compared, agrees | agrees | `extract plain` |
| DataFrame text | `findall` | `df.str.findall(p)` | compared, agrees | agrees | `findall plain` |
| DataFrame text | `fullmatch` | `df.str.fullmatch(p)` | compared, agrees | agrees | `fullmatch plain` |
| DataFrame text | `has` | `df.str.contains(p)` | compared, agrees | agrees | `has literal` |
| DataFrame text | `indicate` | `df.str.get_dummies(sep)` | compared, agrees | agrees | `indicate plain` |
| DataFrame text | `length` | `df.str.len()` | compared, agrees | agrees | `length plain` |
| DataFrame text | `lower` | `df.str.lower()` | compared, differs | unresolved: a difference with no verdict yet | `lower plain` |
| DataFrame text | `lstrip` | `df.str.lstrip()` | compared, agrees | agrees | `lstrip plain` |
| DataFrame text | `matches` | `df.str.match(p)` | compared, agrees | agrees | `matches search` |
| DataFrame text | `normalize` | `df.str.normalize(form)` | compared, differs | unresolved: a difference with no verdict yet | `normalize nfd` |
| DataFrame text | `pad` | `df.str.pad(w)` | compared, agrees | agrees | `pad left` |
| DataFrame text | `partition` | `df.str.partition(sep)` | compared, agrees | agrees | `partition plain` |
| DataFrame text | `replace` | `df.str.replace(a, b)` | compared, agrees | agrees | `replace literal` |
| DataFrame text | `rstrip` | `df.str.rstrip()` | compared, agrees | agrees | `rstrip plain` |
| DataFrame text | `split` | `df.str.split(sep, expand=True)` | compared, agrees | agrees | `split delimiter`, `split limit`, `split regex` |
| DataFrame text | `starts` | `df.str.startswith(x)` | compared, agrees | agrees | `starts plain` |
| DataFrame text | `strip` | `df.str.strip()` | compared, agrees | agrees | `strip plain` |
| DataFrame text | `titlecase` | `df.str.title()` | compared, differs | unresolved: a difference with no verdict yet | `titlecase plain` |
| DataFrame text | `upper` | `df.str.upper()` | compared, differs | unresolved: a difference with no verdict yet | `upper plain` |
| Shelf calendar | `ceil` | `s.dt.ceil(f)` | compared, agrees | agrees | `ceil hour`, `ceil day` |
| Shelf calendar | `date` | `s.dt.normalize()` | compared, agrees | agrees | `date plain` |
| Shelf calendar | `day` | `s.dt.day` | compared, agrees | agrees | `day plain` |
| Shelf calendar | `epoch` | `s.astype("int64")` | compared, agrees | agrees | `epoch seconds`, `epoch millis`, `epoch days` |
| Shelf calendar | `floor` | `s.dt.floor(f)` | compared, agrees | agrees | `floor hour`, `floor day` |
| Shelf calendar | `fmt` | `s.dt.strftime(f)` | compared, agrees | agrees | `fmt plain` |
| Shelf calendar | `hour` | `s.dt.hour` | compared, agrees | agrees | `hour plain` |
| Shelf calendar | `isnat` | `s.isna()` | compared, agrees | agrees | `isnat plain` |
| Shelf calendar | `iso` | `s.dt.isocalendar()` | compared, agrees | agrees | `iso plain` |
| Shelf calendar | `leap` | `s.dt.is_leap_year` | compared, agrees | agrees | `leap plain` |
| Shelf calendar | `localize` | `s.dt.tz_localize(z)` | compared, agrees | agrees | `localize new_york` |
| Shelf calendar | `minute` | `s.dt.minute` | compared, agrees | agrees | `minute plain` |
| Shelf calendar | `month` | `s.dt.month` | compared, agrees | agrees | `month plain` |
| Shelf calendar | `month_end` | `s.dt.is_month_end` | compared, agrees | agrees | `month_end plain` |
| Shelf calendar | `month_name` | `s.dt.month_name()` | compared, agrees | agrees | `month_name plain` |
| Shelf calendar | `month_start` | `s.dt.is_month_start` | compared, agrees | agrees | `month_start plain` |
| Shelf calendar | `period` | `s.dt.to_period(f)` | compared, agrees | agrees | `period month`, `period year` |
| Shelf calendar | `quarter` | `s.dt.quarter` | compared, agrees | agrees | `quarter plain` |
| Shelf calendar | `round` | `s.dt.round(f)` | compared, agrees | agrees | `round hour`, `round day` |
| Shelf calendar | `second` | `s.dt.second` | compared, agrees | agrees | `second plain` |
| Shelf calendar | `shift` | `o + pd.Timedelta(d)` | compared, agrees | agrees | `shift days`, `shift months`, `shift years`, `shift hours` |
| Shelf calendar | `span` | `s.max() - s.min()` | compared, differs | by design: `span` in days counts fully elapsed days and truncates toward zero, so a span of minus one and a half days is -1; pandas `Timedelta.days` floors it to -2. Spans that run forward agree (the mode `Complete` of the span options says this) | `span days`, `span seconds`, `span days_reversed` |
| Shelf calendar | `time` | `s.dt.time` | compared, agrees | agrees | `time plain` |
| Shelf calendar | `tz` | `s.dt.tz_convert(z)` | compared, agrees | agrees | `tz hour`, `tz date` |
| Shelf calendar | `utc` | `s.dt.tz_convert("UTC")` | compared, agrees | agrees | `utc hour` |
| Shelf calendar | `valid` | `s.notna()` | compared, agrees | agrees | `valid plain` |
| Shelf calendar | `week` | `s.dt.isocalendar().week` | compared, agrees | agrees | `week plain` |
| Shelf calendar | `weekday` | `s.dt.weekday` | compared, agrees | agrees | `weekday plain` |
| Shelf calendar | `weekday_name` | `s.dt.day_name()` | compared, agrees | agrees | `weekday_name plain` |
| Shelf calendar | `weekend` | `s.dt.weekday >= 5` | compared, agrees | agrees | `weekend plain` |
| Shelf calendar | `year` | `s.dt.year` | compared, agrees | agrees | `year plain` |
| Shelf calendar | `yearday` | `s.dt.dayofyear` | compared, agrees | agrees | `yearday plain` |
| DataFrame calendar | `ceil` | `df.dt.ceil(f)` | compared, agrees | agrees | `ceil hour` |
| DataFrame calendar | `date` | `df.dt.normalize()` | compared, agrees | agrees | `date plain` |
| DataFrame calendar | `day` | `df.dt.day` | compared, agrees | agrees | `day plain` |
| DataFrame calendar | `epoch` | `df.astype("int64")` | compared, agrees | agrees | `epoch seconds` |
| DataFrame calendar | `floor` | `df.dt.floor(f)` | compared, agrees | agrees | `floor hour` |
| DataFrame calendar | `fmt` | `df.dt.strftime(f)` | compared, agrees | agrees | `fmt plain` |
| DataFrame calendar | `hour` | `df.dt.hour` | compared, agrees | agrees | `hour plain` |
| DataFrame calendar | `isnat` | `df.isna()` | compared, agrees | agrees | `isnat plain` |
| DataFrame calendar | `iso` | `df.dt.isocalendar()` | compared, agrees | agrees | `iso plain` |
| DataFrame calendar | `leap` | `df.dt.is_leap_year` | compared, agrees | agrees | `leap plain` |
| DataFrame calendar | `localize` | `df.dt.tz_localize(z)` | compared, agrees | agrees | `localize new_york` |
| DataFrame calendar | `minute` | `df.dt.minute` | compared, agrees | agrees | `minute plain` |
| DataFrame calendar | `month` | `df.dt.month` | compared, agrees | agrees | `month plain` |
| DataFrame calendar | `month_end` | `df.dt.is_month_end` | compared, agrees | agrees | `month_end plain` |
| DataFrame calendar | `month_name` | `df.dt.month_name()` | compared, agrees | agrees | `month_name plain` |
| DataFrame calendar | `month_start` | `df.dt.is_month_start` | compared, agrees | agrees | `month_start plain` |
| DataFrame calendar | `period` | `df.dt.to_period(f)` | compared, agrees | agrees | `period month` |
| DataFrame calendar | `quarter` | `df.dt.quarter` | compared, agrees | agrees | `quarter plain` |
| DataFrame calendar | `round` | `df.dt.round(f)` | compared, agrees | agrees | `round hour` |
| DataFrame calendar | `second` | `df.dt.second` | compared, agrees | agrees | `second plain` |
| DataFrame calendar | `shift` | `o + pd.Timedelta(d)` | compared, agrees | agrees | `shift days` |
| DataFrame calendar | `span` | `df.max() - df.min()` | compared, agrees | agrees | `span days` |
| DataFrame calendar | `time` | `df.dt.time` | compared, agrees | agrees | `time plain` |
| DataFrame calendar | `tz` | `df.dt.tz_convert(z)` | compared, agrees | agrees | `tz hour` |
| DataFrame calendar | `utc` | `df.dt.tz_convert("UTC")` | compared, agrees | agrees | `utc hour` |
| DataFrame calendar | `valid` | `df.notna()` | compared, agrees | agrees | `valid plain` |
| DataFrame calendar | `week` | `df.dt.isocalendar().week` | compared, agrees | agrees | `week plain` |
| DataFrame calendar | `weekday` | `df.dt.weekday` | compared, agrees | agrees | `weekday plain` |
| DataFrame calendar | `weekday_name` | `df.dt.day_name()` | compared, agrees | agrees | `weekday_name plain` |
| DataFrame calendar | `weekend` | `df.dt.weekday >= 5` | compared, agrees | agrees | `weekend plain` |
| DataFrame calendar | `year` | `df.dt.year` | compared, agrees | agrees | `year plain` |
| DataFrame calendar | `yearday` | `df.dt.dayofyear` | compared, agrees | agrees | `yearday plain` |
| Shelf time series | `add` | `s1.add(o2)` | compared, agrees | agrees | `add exact`, `add backward` |
| Shelf time series | `align_to` | `s.reindex(target, method=m)` | compared, agrees | agrees | `align_to exact`, `align_to backward`, `align_to forward`, `align_to nearest` |
| Shelf time series | `calendar` | builds year, month, day, hour and weekday columns from the axis in one call; pandas gives each with .dt | no pandas equivalent | by design: no counterpart |  |
| Shelf time series | `diff` | `s.diff()` | compared, agrees | agrees | `diff`, `diff three` |
| Shelf time series | `div` | `s1.div(o2)` | compared, agrees | agrees | `div exact` |
| Shelf time series | `eq` | `s1.eq(o2)` | compared, agrees | agrees; by design, a missing input stays missing where pandas answers false | `eq exact` |
| Shelf time series | `ewm` | `s.ewm(alpha=a).mean()` | compared, agrees | agrees | `ewm_mean`, `ewm std`, `ewm var`, `ewm not_adjusted`, `ewm ignore_nulls`, `ewm alpha_large` |
| Shelf time series | `expanding` | `s.expanding().mean()` | compared, agrees | agrees | `expanding mean`, `expanding sum`, `expanding max` |
| Shelf time series | `fill_gaps` | `s.asfreq(f).ffill()` | compared, agrees | agrees | `fill_gaps forward`, `fill_gaps backward`, `fill_gaps zero`, `fill_gaps constant` |
| Shelf time series | `ge` | `s1.ge(o2)` | compared, agrees | agrees; by design, a missing input stays missing where pandas answers false | `ge exact` |
| Shelf time series | `grouped` | time-series operations inside groups; pandas does this with groupby plus rolling | no pandas equivalent | by design: no counterpart |  |
| Shelf time series | `gt` | `s1.gt(o2)` | compared, agrees | agrees; by design, a missing input stays missing where pandas answers false | `gt exact` |
| Shelf time series | `lag` | `s.shift(k)` | compared, agrees | agrees | `lag one`, `lag five` |
| Shelf time series | `lag_block` | several lags as columns in one call; pandas needs shift in a loop | no pandas equivalent | by design: no counterpart |  |
| Shelf time series | `le` | `s1.le(o2)` | compared, agrees | agrees; by design, a missing input stays missing where pandas answers false | `le exact` |
| Shelf time series | `lead` | `s.shift(-k)` | compared, agrees | agrees | `lead one`, `lead five` |
| Shelf time series | `log_returns` | `np.log(o).diff()` | compared, agrees | agrees | `log_returns positive` |
| Shelf time series | `lt` | `s1.lt(o2)` | compared, agrees | agrees; by design, a missing input stays missing where pandas answers false | `lt exact` |
| Shelf time series | `mul` | `s1.mul(o2)` | compared, agrees | agrees | `mul exact` |
| Shelf time series | `ne` | `s1.ne(o2)` | compared, agrees | agrees; by design, a missing input stays missing where pandas answers false | `ne exact` |
| Shelf time series | `resample` | `s.resample(f).agg(op)` | compared, agrees | agrees | `resample sum`, `resample mean`, `resample count`, `resample first`, `resample max` |
| Shelf time series | `returns` | `s.pct_change()` | compared, agrees | agrees | `returns positive`, `returns five` |
| Shelf time series | `rolling` | `s.rolling(n).mean()` | compared, agrees | agrees | `rolling_mean`, `rolling sum`, `rolling min`, `rolling max`, `rolling std`, `rolling var`, `rolling mean_wide`, `rolling sum_min_count` |
| Shelf time series | `rolling_block` | several windows and statistics as columns in one call; pandas needs rolling in a loop | no pandas equivalent | by design: no counterpart |  |
| Shelf time series | `sort` | `s.sort_index()` | compared, agrees | agrees | `sort ascending`, `sort descending` |
| Shelf time series | `sub` | `s1.sub(o2)` | compared, agrees | agrees | `sub exact` |
| Shelf time series | `timed` | runs a function on the series with its axis attached; no counterpart | no pandas equivalent | by design: no counterpart |  |
| Shelf time series | `zscore_rolling` | `(o - s.rolling(n).mean()) / s.rolling(n).std()` | compared, agrees | agrees | `zscore_rolling plain` |
| DataFrame time series | `add` | `df1.add(o2)` | compared, agrees | agrees | `add exact`, `add backward` |
| DataFrame time series | `align_to` | `df.reindex(target, method=m)` | compared, agrees | agrees | `align_to exact`, `align_to backward`, `align_to forward`, `align_to nearest` |
| DataFrame time series | `asfreq` | `df.asfreq(f)` | compared, agrees | agrees | `asfreq last` |
| DataFrame time series | `bounded` | window with per-row bounds given by a function; pandas has no equivalent | no pandas equivalent | by design: no counterpart |  |
| DataFrame time series | `calendar` | builds year, month, day, hour and weekday columns from the axis in one call; pandas gives each with .dt | no pandas equivalent | by design: no counterpart |  |
| DataFrame time series | `diff` | `df.diff()` | compared, agrees | agrees | `diff one` |
| DataFrame time series | `div` | `df1.div(o2)` | compared, agrees | agrees | `div exact` |
| DataFrame time series | `eq` | `df1.eq(o2)` | compared, agrees | agrees; by design, a missing input stays missing where pandas answers false | `eq exact` |
| DataFrame time series | `ewm` | `df.ewm(alpha=a).mean()` | compared, agrees | agrees | `ewm mean` |
| DataFrame time series | `expanding` | `df.expanding().mean()` | compared, agrees | agrees | `expanding mean` |
| DataFrame time series | `fill_gaps` | `df.asfreq(f).ffill()` | compared, agrees | agrees | `fill_gaps forward`, `fill_gaps backward`, `fill_gaps zero` |
| DataFrame time series | `ge` | `df1.ge(o2)` | compared, agrees | agrees; by design, a missing input stays missing where pandas answers false | `ge exact` |
| DataFrame time series | `grouped` | time-series operations inside groups; pandas does this with groupby plus rolling | no pandas equivalent | by design: no counterpart |  |
| DataFrame time series | `gt` | `df1.gt(o2)` | compared, agrees | agrees; by design, a missing input stays missing where pandas answers false | `gt exact` |
| DataFrame time series | `insert_gaps` | `df.asfreq(f)` | compared, agrees | agrees | `insert_gaps plain` |
| DataFrame time series | `lag` | `df.shift(k)` | compared, agrees | agrees | `lag one` |
| DataFrame time series | `lag_block` | several lags as columns in one call; pandas needs shift in a loop | no pandas equivalent | by design: no counterpart |  |
| DataFrame time series | `le` | `df1.le(o2)` | compared, agrees | agrees; by design, a missing input stays missing where pandas answers false | `le exact` |
| DataFrame time series | `lead` | `df.shift(-k)` | compared, agrees | agrees | `lead five` |
| DataFrame time series | `log_returns` | `np.log(o).diff()` | compared, agrees | agrees | `log_returns positive` |
| DataFrame time series | `lt` | `df1.lt(o2)` | compared, agrees | agrees; by design, a missing input stays missing where pandas answers false | `lt exact` |
| DataFrame time series | `mul` | `df1.mul(o2)` | compared, agrees | agrees | `mul exact` |
| DataFrame time series | `ne` | `df1.ne(o2)` | compared, agrees | agrees; by design, a missing input stays missing where pandas answers false | `ne exact` |
| DataFrame time series | `resample` | `df.resample(f).agg(op)` | compared, agrees | agrees | `resample sum`, `resample mean` |
| DataFrame time series | `returns` | `df.pct_change()` | compared, agrees | agrees | `returns positive` |
| DataFrame time series | `rolling` | `df.rolling(n).mean()` | compared, agrees | agrees | `rolling mean`, `rolling sum`, `rolling min`, `rolling max` |
| DataFrame time series | `rolling_block` | several windows and statistics as columns in one call; pandas needs rolling in a loop | no pandas equivalent | by design: no counterpart |  |
| DataFrame time series | `sort` | `df.sort_index()` | compared, agrees | agrees | `sort ascending`, `sort descending` |
| DataFrame time series | `sub` | `df1.sub(o2)` | compared, agrees | agrees | `sub exact` |
| DataFrame time series | `timed` | runs a function on the series with its axis attached; no counterpart | no pandas equivalent | by design: no counterpart |  |
| DataFrame time series | `weigh` | `df.rolling(n).apply(weighted mean)` | compared, agrees | agrees | `weigh mean` |
| DataFrame time series | `window` | `df.rolling(n).agg(op)` | compared, agrees | agrees | `window specs` |
| DataFrame time series | `zscore_rolling` | `(o - df.rolling(n).mean()) / df.rolling(n).std()` | compared, agrees | agrees | `zscore_rolling plain` |
| DataFrame resample | `asfreq` | `df.resample(f).asfreq()` | compared, agrees | agrees | `resampler asfreq` |
| DataFrame resample | `bfill` | `df.resample(f).bfill()` | compared, agrees | agrees | `resampler bfill` |
| DataFrame resample | `count` | `df.resample(f).count()` | compared, agrees | agrees | `resampler count` |
| DataFrame resample | `ffill` | `df.resample(f).ffill()` | compared, agrees | agrees | `resampler ffill` |
| DataFrame resample | `first` | `df.resample(f).first()` | compared, agrees | agrees | `resampler first` |
| DataFrame resample | `last` | `df.resample(f).last()` | compared, agrees | agrees | `resampler last` |
| DataFrame resample | `max` | `df.resample(f).max()` | compared, agrees | agrees | `resampler max` |
| DataFrame resample | `mean` | `df.resample(f).mean()` | compared, agrees | agrees | `resampler mean` |
| DataFrame resample | `min` | `df.resample(f).min()` | compared, agrees | agrees | `resampler min` |
| DataFrame resample | `nearest` | `df.resample(f).nearest()` | compared, agrees | agrees | `resampler nearest` |
| DataFrame resample | `sum` | `df.resample(f).sum()` | compared, agrees | agrees | `resampler sum` |
| DataFrame window | `count` | `df.rolling(w).count()` | compared, agrees | agrees | `window count` |
| DataFrame window | `max` | `df.rolling(w).max()` | compared, agrees | agrees | `window max` |
| DataFrame window | `mean` | `df.rolling(w).mean()` | compared, agrees | agrees | `window mean` |
| DataFrame window | `min` | `df.rolling(w).min()` | compared, agrees | agrees | `window min` |
| DataFrame window | `sum` | `df.rolling(w).sum()` | compared, agrees | agrees | `window sum` |
| Shelf group | `agg` | `s.groupby(k).agg(spec)` | compared, agrees | agrees | `agg specs` |
| Shelf group | `by` | `s.groupby(k)` | compared, agrees | agrees | `count plain`, `ndistinct plain`, `sum plain`, `mean plain`, `median plain`, `min plain`, `max plain`, `std plain`, `var plain`, `mode plain`, `agg specs`, `transform op`, `transform specs`, `filter groups` |
| Shelf group | `count` | `s.groupby(k).count()` | compared, agrees | agrees | `count plain` |
| Shelf group | `filter` | `s.groupby(k).filter(fn)` | compared, agrees | agrees | `filter groups` |
| Shelf group | `max` | `s.groupby(k).max()` | compared, agrees | agrees | `max plain` |
| Shelf group | `mean` | `s.groupby(k).mean()` | compared, agrees | agrees | `mean plain` |
| Shelf group | `median` | `s.groupby(k).median()` | compared, agrees | agrees | `median plain` |
| Shelf group | `min` | `s.groupby(k).min()` | compared, agrees | agrees | `min plain` |
| Shelf group | `mode` | `s.groupby(k).agg(lambda x: x.mode())` | compared, agrees | agrees | `mode plain` |
| Shelf group | `ndistinct` | `s.groupby(k).nunique()` | compared, agrees | agrees | `ndistinct plain` |
| Shelf group | `std` | `s.groupby(k).std()` | compared, agrees | agrees | `std plain` |
| Shelf group | `sum` | `s.groupby(k).sum()` | compared, agrees | agrees | `sum plain` |
| Shelf group | `transform` | `s.groupby(k).transform(fn)` | compared, agrees | agrees | `transform op`, `transform specs` |
| Shelf group | `var` | `s.groupby(k).var()` | compared, agrees | agrees | `var plain` |
| DataFrame group | `agg` | `df.groupby(k).agg(spec)` | compared, agrees | agrees | `agg specs` |
| DataFrame group | `by` | `df.groupby(k)` | compared, agrees | agrees | `group_sum`, `count plain`, `ndistinct plain`, `sum plain`, `mean plain`, `median plain`, `min plain`, `max plain`, `std plain`, `var plain`, `mode plain`, `mode_ties plain`, `sum two_keys`, `mean sorted`, `sum keepnull`, `sum dropnull`, `agg specs`, `transform specs`, `filter groups` |
| DataFrame group | `count` | `df.groupby(k).count()` | compared, agrees | agrees | `group_count`, `count plain` |
| DataFrame group | `filter` | `df.groupby(k).filter(fn)` | compared, agrees | agrees | `filter groups` |
| DataFrame group | `max` | `df.groupby(k).max()` | compared, agrees | agrees | `max plain` |
| DataFrame group | `mean` | `df.groupby(k).mean()` | compared, agrees | agrees | `group_mean`, `mean plain`, `mean sorted` |
| DataFrame group | `median` | `df.groupby(k).median()` | compared, agrees | agrees | `median plain` |
| DataFrame group | `min` | `df.groupby(k).min()` | compared, agrees | agrees | `min plain` |
| DataFrame group | `mode` | `df.groupby(k).agg(lambda x: x.mode())` | compared, agrees | agrees | `mode plain` |
| DataFrame group | `mode_ties` | `df.groupby(k).agg(lambda x: x.mode())` | compared, agrees | agrees | `mode_ties plain` |
| DataFrame group | `ndistinct` | `df.groupby(k).nunique()` | compared, agrees | agrees | `ndistinct plain` |
| DataFrame group | `std` | `df.groupby(k).std()` | compared, agrees | agrees | `std plain` |
| DataFrame group | `sum` | `df.groupby(k).sum()` | compared, agrees | agrees | `group_sum`, `sum plain`, `sum two_keys`, `sum keepnull`, `sum dropnull` |
| DataFrame group | `transform` | `df.groupby(k).transform(fn)` | compared, agrees | agrees | `transform specs` |
| DataFrame group | `var` | `df.groupby(k).var()` | compared, agrees | agrees | `var plain` |
| DataFrame group | `yield` | returns the grouped result as a frame; pandas returns it from each aggregation | no pandas equivalent | by design: no counterpart |  |
| Shelf sort | `asc` | `s.sort_values(ascending=True)` | compared, agrees | agrees | `sort_asc plain` |
| Shelf sort | `desc` | `s.sort_values(ascending=False)` | compared, agrees | agrees | `sort_desc plain` |
| Shelf sort | `done` | ends the sort plan and returns the result; pandas sorts in one call | no pandas equivalent | by design: no counterpart |  |
| DataFrame sort | `asc` | `df.sort_values(ascending=True)` | compared, agrees | agrees | `sort ascending` |
| DataFrame sort | `by` | `df.sort_values(by)` | compared, agrees | agrees | `sort`, `order plain`, `order ties`, `order nulls_first`, `order two_keys`, `sort plain`, `sort descending`, `sort ties`, `sort ties_descending`, `sort nulls_last`, `sort ascending`, `sort nulls_first`, `sort descending_nulls_first`, `sort two_keys`, `sort two_keys_descending`, `sort then`, `sort then_descending`, `sort head`, `sort tail`, `sort two_keys_head`, `sort text`, `sort text_descending` |
| DataFrame sort | `desc` | `df.sort_values(ascending=False)` | compared, agrees | agrees | `sort descending`, `sort ties_descending`, `sort descending_nulls_first`, `sort two_keys_descending`, `sort then_descending`, `sort text_descending` |
| DataFrame sort | `head` | `df.sort_values(by).head(n)` | compared, agrees | agrees | `sort head`, `sort two_keys_head` |
| DataFrame sort | `nulls_first` | `df.sort_values(na_position="first")` | compared, agrees | agrees | `order nulls_first`, `sort nulls_first`, `sort descending_nulls_first` |
| DataFrame sort | `nulls_last` | `df.sort_values(na_position="last")` | compared, agrees | agrees | `sort nulls_last` |
| DataFrame sort | `order` | `df.sort_values(by, ascending=list)` | compared, agrees | agrees | `order plain`, `order ties`, `order nulls_first`, `order two_keys` |
| DataFrame sort | `tail` | `df.sort_values(by).tail(n)` | compared, agrees | agrees | `sort tail` |
| DataFrame sort | `then` | `df.sort_values([a, b])` | compared, agrees | agrees | `sort then`, `sort then_descending` |
| DataFrame sort | `within` | `df.groupby(k).apply(sort)` | compared, agrees | agrees | `sort_within city` |
| DataFrame sort | `yield` | ends the sort plan and returns the result; pandas sorts in one call | no pandas equivalent | by design: no counterpart | `sort`, `sort plain`, `sort descending`, `sort ties`, `sort ties_descending`, `sort nulls_last`, `sort ascending`, `sort nulls_first`, `sort descending_nulls_first`, `sort two_keys`, `sort two_keys_descending`, `sort then`, `sort then_descending`, `sort head`, `sort tail`, `sort two_keys_head`, `sort text`, `sort text_descending` |
| Shelf labels | `align` | `s.align(other)` | compared, agrees | agrees | `align plain` |
| Shelf labels | `diff` | `s.index.difference(other)` | compared, agrees | agrees | `diff plain` |
| Shelf labels | `distinct` | `s.index.unique()` | compared, agrees | agrees | `distinct plain`, `distinct keep_null` |
| Shelf labels | `duplicated` | `s.index.duplicated()` | compared, agrees | agrees | `duplicated first`, `duplicated last` |
| Shelf labels | `fillnull` | `s.index.fillna(v)` | compared, agrees | agrees | `fillnull plain` |
| Shelf labels | `find` | `s.index.get_loc(label)` | compared, agrees | agrees | `find targets` |
| Shelf labels | `freq` | `s.index.value_counts()` | compared, agrees | agrees | `freq plain` |
| Shelf labels | `has` | `s.index.isin(labels)` | compared, agrees | agrees | `has values` |
| Shelf labels | `intersect` | `s.index.intersection(other)` | compared, agrees | agrees | `intersect plain` |
| Shelf labels | `isnull` | `s.index.isna()` | compared, agrees | agrees | `isnull plain` |
| Shelf labels | `map` | `s.index.map(fn)` | compared, agrees | agrees | `label_map tag` |
| Shelf labels | `monotonic` | `s.index.is_monotonic_increasing` | compared, agrees | agrees | `monotonic unsorted`, `monotonic sorted` |
| Shelf labels | `notnull` | `s.index.notna()` | compared, agrees | agrees | `notnull plain` |
| Shelf labels | `pos` | `s.index.get_indexer(labels)` | compared, agrees | agrees | `label_pos one` |
| Shelf labels | `range` | the labels between two bounds; pandas selects with .loc[a:b] | no pandas equivalent | by design: no counterpart |  |
| Shelf labels | `repeated` | `s.index.duplicated(keep=False)` | compared, agrees | agrees | `repeated plain` |
| Shelf labels | `reset` | `s.reset_index(drop=True)` | compared, agrees | agrees | `reset plain` |
| Shelf labels | `set` | `s.set_axis(labels)` | compared, agrees | agrees | `label_set text` |
| Shelf labels | `slice` | `s.loc[a:b]` | compared, agrees | agrees | `slice position` |
| Shelf labels | `sort` | `s.sort_index()` | compared, agrees | agrees | `sort ascending`, `sort descending` |
| Shelf labels | `symdiff` | `s.index.symmetric_difference(other)` | compared, agrees | agrees | `symdiff plain` |
| Shelf labels | `take` | `s.take(idx)` | compared, agrees | agrees | `take plain` |
| Shelf labels | `unite` | `s.index.union(other)` | compared, agrees | agrees | `unite plain` |
| Shelf labels | `values` | `s.index.values` | compared, agrees | agrees | `values plain` |
| DataFrame labels | `align` | `df.align(other)` | compared, agrees | agrees | `align plain` |
| DataFrame labels | `codes` | `df.index.factorize()[0]` | compared, agrees | agrees | `labels_codes plain` |
| DataFrame labels | `depth` | `df.index.nlevels` | stored value, not timed | agrees by definition: both return the value the object already holds; not timed |  |
| DataFrame labels | `diff` | `df.index.difference(other)` | compared, agrees | agrees | `diff plain` |
| DataFrame labels | `distinct` | `df.index.unique()` | compared, agrees | agrees | `distinct plain` |
| DataFrame labels | `drop` | `df.drop(labels)` | compared, agrees | agrees | `labels_drop level` |
| DataFrame labels | `duplicated` | `df.index.duplicated()` | compared, agrees | agrees | `duplicated first`, `duplicated last` |
| DataFrame labels | `fillnull` | `df.index.fillna(v)` | compared, agrees | agrees | `labels_fillnull text` |
| DataFrame labels | `find` | `df.index.get_loc(label)` | compared, agrees | agrees | `find targets` |
| DataFrame labels | `freq` | `df.index.value_counts()` | compared, agrees | agrees | `freq plain` |
| DataFrame labels | `has` | `df.index.isin(labels)` | compared, agrees | agrees | `has values` |
| DataFrame labels | `intersect` | `df.index.intersection(other)` | compared, agrees | agrees | `intersect plain` |
| DataFrame labels | `isnull` | `df.index.isna()` | compared, agrees | agrees | `labels_isnull plain` |
| DataFrame labels | `levels` | `df.index.levels` | compared, agrees | agrees | `labels_levels plain` |
| DataFrame labels | `map` | `df.index.map(fn)` | compared, agrees | agrees | `labels_map tag` |
| DataFrame labels | `monotonic` | `df.index.is_monotonic_increasing` | compared, agrees | agrees | `monotonic unsorted` |
| DataFrame labels | `names` | `df.index.names` | stored value, not timed | agrees by definition: both return the value the object already holds; not timed |  |
| DataFrame labels | `notnull` | `df.index.notna()` | compared, agrees | agrees | `labels_notnull plain` |
| DataFrame labels | `order` | `df.index.argsort()` | compared, agrees | agrees | `labels_order levels` |
| DataFrame labels | `part` | `df.index.get_level_values(i)` | compared, agrees | agrees | `part level` |
| DataFrame labels | `pos` | `df.index.get_indexer(labels)` | compared, agrees | agrees | `labels_pos one` |
| DataFrame labels | `rename` | `df.rename(index=map)` | compared, agrees | agrees | `labels_rename level` |
| DataFrame labels | `repeated` | `df.index.duplicated(keep=False)` | compared, agrees | agrees | `repeated plain` |
| DataFrame labels | `reset` | `df.reset_index(drop=True)` | compared, agrees | agrees | `reset plain` |
| DataFrame labels | `set` | `df.set_axis(labels)` | compared, agrees | agrees | `set shelf` |
| DataFrame labels | `slice` | `df.loc[a:b]` | compared, agrees | agrees | `slice position` |
| DataFrame labels | `sort` | `df.sort_index()` | compared, agrees | agrees | `sort ascending`, `sort descending`, `sort two_levels` |
| DataFrame labels | `swap` | `df.swaplevel()` | compared, agrees | agrees | `labels_swap levels` |
| DataFrame labels | `symdiff` | `df.index.symmetric_difference(other)` | compared, agrees | agrees | `symdiff plain` |
| DataFrame labels | `take` | `df.take(idx)` | compared, agrees | agrees | `take plain` |
| DataFrame labels | `unite` | `df.index.union(other)` | compared, agrees | agrees | `unite plain` |
| DataFrame labels | `values` | `df.index.values` | compared, agrees | agrees | `values plain` |
| Shelf cast | `duration` | `pd.to_timedelta(o)` | compared, agrees | agrees | `cast_duration nanos` |
| Shelf cast | `note` | `s.astype(str)` | compared, agrees | agrees | `cast_note integers` |
| Shelf cast | `series` | `pd.to_numeric(o)` | compared, agrees | agrees | `cast_series text` |
| Shelf cast | `timeline` | `pd.to_datetime(o)` | compared, agrees | agrees | `cast_timeline iso` |
| DataFrame cast | `duration` | `pd.to_timedelta(o)` | compared, agrees | agrees | `cast_duration nanos` |
| DataFrame cast | `note` | `df.astype(str)` | compared, agrees | agrees | `cast_note integers` |
| DataFrame cast | `series` | `pd.to_numeric(o)` | compared, agrees | agrees | `cast_series text` |
| DataFrame cast | `timeline` | `pd.to_datetime(o)` | compared, agrees | agrees | `cast_timeline iso` |
| DataFrame contingency | `condition` | restricts the table to cells that meet a condition; pandas selects on the crosstab result | no pandas equivalent | by design: no counterpart |  |
| DataFrame contingency | `dims` | `ct.index.names + ct.columns.names` | stored value, not timed | agrees by definition: both return the value the object already holds; not timed |  |
| DataFrame contingency | `facet` | splits a table by one dimension into slices; pandas selects with .xs | no pandas equivalent | by design: no counterpart |  |
| DataFrame contingency | `freq` | `pd.crosstab(a, b)` | compared, agrees | agrees | `contingency_freq plain` |
| DataFrame contingency | `marginalize` | `pd.crosstab(a, b, margins=True)` | compared, agrees | agrees | `contingency_marginalize one` |
| DataFrame contingency | `ndim` | `ct.ndim` | stored value, not timed | agrees by definition: both return the value the object already holds; not timed |  |
| DataFrame contingency | `shape` | `ct.shape` | stored value, not timed | agrees by definition: both return the value the object already holds; not timed |  |
| DataFrame contingency | `share` | `pd.crosstab(a, b, normalize=True)` | compared, agrees | agrees | `contingency_share plain` |
| DataFrame contingency | `slice` | `ct.loc[...]` | compared, agrees | agrees | `contingency_slice one` |
| DataFrame contingency | `to_array` | `ct.to_numpy()` | compared, agrees | agrees | `contingency_to_array plain` |
| DataFrame contingency | `to_frame` | `ct.reset_index()` | compared, agrees | agrees | `contingency_to_frame rows` |
| DataFrame column selection | `duration` | `df.select_dtypes("timedelta")` | compared, agrees | agrees | `feataxis_duration text` |
| DataFrame column selection | `like` | `df.filter(like=text)` | compared, agrees | agrees | `feataxis_like text` |
| DataFrame column selection | `match` | `df.filter(regex=pattern)` | compared, agrees | agrees | `feataxis_match text` |
| DataFrame column selection | `note` | `df.select_dtypes("object")` | compared, agrees | agrees | `feataxis_note text` |
| DataFrame column selection | `prefix` | `df.add_prefix(p)` | compared, agrees | agrees | `feataxis_prefix text` |
| DataFrame column selection | `series` | `df.select_dtypes(["integer", "floating"])` | compared, agrees | agrees | `feataxis_series text` |
| DataFrame column selection | `suffix` | `df.add_suffix(p)` | compared, agrees | agrees | `feataxis_suffix text` |
| DataFrame column selection | `timeline` | `df.select_dtypes("datetime")` | compared, agrees | agrees | `feataxis_timeline text` |
| DataFrame case selection | `at` | `df.at[label, col]` | compared, agrees | agrees | `case_at row` |
| DataFrame case selection | `labels` | `df.index` | compared, agrees | agrees | `case_labels one` |
| DataFrame case selection | `pick` | `df.loc[labels]` | compared, agrees | agrees | `case_pick one` |
| DataFrame case selection | `slice` | `df.iloc[a:b]` | compared, agrees | agrees | `case_slice range` |
| DataFrame case selection | `span` | the first and last case label; pandas takes index[0] and index[-1] | no pandas equivalent | by design: no counterpart |  |
| DataFrame case selection | `take` | `df.take(idx)` | compared, agrees | agrees | `case_take rows` |
| DataFrame case selection | `where` | `df.where(mask)` | compared, agrees | agrees | `case_where mask` |
| DataFrame SQL | `execute` | runs a SQL statement on the frame; pandas has no SQL of its own | no pandas equivalent | by design: no counterpart | `select filter`, `select expression`, `select order_limit`, `aggregate whole`, `aggregate group`, `aggregate having`, `select distinct`, `join second_source`, `join left` |
| DataFrame SQL | `prepare` | prepares a SQL statement with parameters; pandas has no SQL of its own | no pandas equivalent | by design: no counterpart |  |
| DataFrame prepared SQL | `execute` | runs a SQL statement on the frame; pandas has no SQL of its own | no pandas equivalent | by design: no counterpart |  |
