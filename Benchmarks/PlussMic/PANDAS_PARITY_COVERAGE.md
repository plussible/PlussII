# Method coverage of the pandas comparison

Every public `Shelf` and `DataFrame` method (and the methods of their accessors) with the pandas call it is compared with, or the
reason there is none. This file is written by `report.py`; the statuses come from `results.json`.

| Family | Method | pandas call | Status | Calls that cover it |
| --- | --- | --- | --- | --- |
| Shelf | `abs` | `s.abs()` | compared, agrees | `abs`, `abs plain` |
| Shelf | `add` | `s.add(x)` | compared, agrees | `add`, `add scalar`, `add shelf` |
| Shelf | `align` | `s.align(other)` | not yet compared |  |
| Shelf | `all` | `s.all()` | compared, agrees | `all mixed`, `all true` |
| Shelf | `any` | `s.any()` | compared, agrees | `any mixed`, `any false` |
| Shelf | `append` | `pd.concat([s, other])` | not yet compared |  |
| Shelf | `arrange` | `s.sort_values()` | compared, agrees | `sort`, `arrange plain`, `arrange descending`, `arrange ties`, `arrange ties_descending`, `arrange nulls_last`, `arrange nulls_first`, `arrange descending_nulls_last`, `arrange descending_nulls_first`, `arrange text`, `arrange text_descending` |
| Shelf | `as_duration` | exposes the stored payload, no counterpart | no pandas equivalent |  |
| Shelf | `as_note` | exposes the stored payload, no counterpart | no pandas equivalent |  |
| Shelf | `as_series` | exposes the stored payload, no counterpart | no pandas equivalent |  |
| Shelf | `as_timeline` | exposes the stored payload, no counterpart | no pandas equivalent |  |
| Shelf | `astype` | `s.astype(t)` | not yet compared |  |
| Shelf | `between` | `s.between(a, b)` | compared, agrees | `between open`, `between closed` |
| Shelf | `bfill` | `s.bfill()` | compared, agrees | `bfill plain`, `bfill limit`, `bfill run`, `bfill run_limit` |
| Shelf | `bottom` | `s.nsmallest(n)` | compared, agrees | `bottom plain` |
| Shelf | `bounded` | window with per-row bounds given by a function; pandas has no equivalent | no pandas equivalent |  |
| Shelf | `bucketize` | `pd.cut(s, bins)` | not yet compared |  |
| Shelf | `casefold` | `s.str.casefold()` | not yet compared |  |
| Shelf | `cast` | entry to the cast accessor, compared under its own methods | no pandas equivalent |  |
| Shelf | `chars` | `s.str.slice(a, b, c)` | not yet compared |  |
| Shelf | `clip` | `s.clip(lo, hi)` | compared, agrees | `clip`, `clip plain` |
| Shelf | `compare` | `s.ne(x)` | compared, agrees | `compare scalar` |
| Shelf | `corr` | `s.corr()` | compared, agrees | `corr`, `corr spearman`, `corr kendall` |
| Shelf | `corr_with` | `s.corrwith(other)` | compared, agrees | `corr_with pearson` |
| Shelf | `count` | `s.count()` | compared, agrees | `count values`, `count bool` |
| Shelf | `covar` | `s.cov()` | compared, agrees | `covar ddof1`, `covar ddof0` |
| Shelf | `csmax` | `s.idxmax()` | compared, agrees | `csmax plain` |
| Shelf | `csmin` | `s.idxmin()` | compared, agrees | `csmin plain` |
| Shelf | `cummax` | `s.cummax()` | compared, agrees | `cummax plain`, `cummax keepnull` |
| Shelf | `cummin` | `s.cummin()` | compared, agrees | `cummin plain` |
| Shelf | `cumprod` | `s.cumprod()` | compared, agrees | `cumprod plain` |
| Shelf | `cumsum` | `s.cumsum()` | compared, agrees | `cumsum`, `cumsum keepnull` |
| Shelf | `defined` | whether the handle owns data; pandas objects always do | no pandas equivalent |  |
| Shelf | `describe` | `s.describe()` | compared, agrees | `describe plain` |
| Shelf | `distinct` | `s.drop_duplicates()` | compared, agrees | `distinct plain` |
| Shelf | `div` | `s.div(x)` | compared, agrees | `div scalar`, `div shelf` |
| Shelf | `dropinf` | `rows kept where ~np.isinf(s)` | compared, agrees | `dropinf plain` |
| Shelf | `dropinvalid` | `rows kept where neither missing nor infinite` | compared, agrees | `dropinvalid plain` |
| Shelf | `dropnan` | `rows kept where ~np.isnan(s)` | compared, agrees | `dropnan plain` |
| Shelf | `dropneginf` | `rows kept where ~np.isneginf(s)` | compared, agrees | `dropneginf plain` |
| Shelf | `dropnull` | `s.dropna()` | compared, agrees | `dropna` |
| Shelf | `dropposinf` | `rows kept where ~np.isposinf(s)` | compared, agrees | `dropposinf plain` |
| Shelf | `dtype` | `s.dtype` | not yet compared |  |
| Shelf | `duplicated` | `s.duplicated()` | compared, agrees | `duplicated first`, `duplicated last` |
| Shelf | `encode` | base64 and hex text encodings; pandas str.encode gives bytes, not the same text | no pandas equivalent |  |
| Shelf | `ends` | `s.str.endswith(x)` | not yet compared |  |
| Shelf | `eq` | `s.eq(x)` | compared, agrees | `eq scalar`, `eq shelf`, `eq missing` |
| Shelf | `exp` | `np.exp(s)` | compared, agrees | `exp plain` |
| Shelf | `extract` | `s.str.extract(p)` | not yet compared |  |
| Shelf | `ffill` | `s.ffill()` | compared, agrees | `ffill plain`, `ffill limit`, `ffill run`, `ffill run_limit` |
| Shelf | `fillinf` | `s.where(~np.isinf(s), v)` | compared, agrees | `fillinf plain` |
| Shelf | `fillinvalid` | `s.where(~(s.isna() | np.isinf(s)), v)` | compared, agrees | `fillinvalid plain` |
| Shelf | `fillnan` | `s.where(~np.isnan(s), v)` | compared, agrees | `fillnan plain` |
| Shelf | `fillneginf` | `s.where(~np.isneginf(s), v)` | compared, agrees | `fillneginf plain` |
| Shelf | `fillnull` | `s.fillna(0.0)` | compared, agrees | `fillna` |
| Shelf | `fillnull_` | `s.fillna(0.0) assigned back, the in-place form` | not yet compared |  |
| Shelf | `fillposinf` | `s.where(~np.isposinf(s), v)` | compared, agrees | `fillposinf plain` |
| Shelf | `filter` | `s[mask]` | compared, agrees | `filter` |
| Shelf | `floordiv` | `s.floordiv(x)` | compared, agrees | `floordiv scalar`, `floordiv shelf` |
| Shelf | `flow` | applies a user function once to the whole object; pandas pipe is the same idea but there is no value to compare | no pandas equivalent |  |
| Shelf | `fold` | applies a user function once to the whole object, like flow | no pandas equivalent |  |
| Shelf | `framerize` | `s.to_frame()` | not yet compared |  |
| Shelf | `freq` | `s.value_counts()` | compared, agrees | `freq plain` |
| Shelf | `fullmatch` | `s.str.fullmatch(p)` | not yet compared |  |
| Shelf | `ge` | `s.ge(x)` | compared, agrees | `ge scalar`, `ge shelf` |
| Shelf | `group` | entry to the group accessor, compared under its own methods | no pandas equivalent |  |
| Shelf | `gt` | `s.gt(x)` | compared, agrees | `gt scalar`, `gt shelf` |
| Shelf | `has` | `s.isin([v])` | not yet compared |  |
| Shelf | `head` | `s.head(n)` | compared, agrees | `head plain` |
| Shelf | `indicate` | `s.str.get_dummies(sep)` | not yet compared |  |
| Shelf | `info` | prints a summary to a stream, the layout differs by design | no pandas equivalent |  |
| Shelf | `info_string` | the summary as text, the layout differs by design | no pandas equivalent |  |
| Shelf | `interp` | `s.interpolate()` | compared, agrees | `interp plain`, `interp limit`, `interp run`, `interp run_limit` |
| Shelf | `invalid` | `s.isna() | np.isinf(s)` | compared, agrees | `invalid plain` |
| Shelf | `isfinite` | `np.isfinite(s)` | compared, agrees | `isfinite plain` |
| Shelf | `isinf` | `np.isinf(s)` | compared, agrees | `isinf plain` |
| Shelf | `isnan` | `np.isnan(s)` | compared, agrees | `isnan plain` |
| Shelf | `isneginf` | `np.isneginf(s)` | compared, agrees | `isneginf plain` |
| Shelf | `isnull` | `s.isna()` | compared, agrees | `isnull plain` |
| Shelf | `isposinf` | `np.isposinf(s)` | compared, agrees | `isposinf plain` |
| Shelf | `kind` | the stored payload kind; pandas has dtypes | no pandas equivalent |  |
| Shelf | `kindelize` | conversion to another PlussMic type | no pandas equivalent |  |
| Shelf | `kurtosis` | `s.kurt()` | compared, agrees | `kurtosis plain` |
| Shelf | `label` | entry to the label accessor, compared under its own methods | no pandas equivalent |  |
| Shelf | `land` | `s & other` | compared, agrees | `land shelf` |
| Shelf | `le` | `s.le(x)` | compared, agrees | `le scalar`, `le shelf` |
| Shelf | `length` | `s.str.len()` | not yet compared |  |
| Shelf | `log` | `np.log(s)` | compared, agrees | `log plain` |
| Shelf | `lor` | `s | other` | compared, agrees | `lor shelf` |
| Shelf | `lower` | `s.str.lower()` | not yet compared |  |
| Shelf | `lstrip` | `s.str.lstrip()` | not yet compared |  |
| Shelf | `lt` | `s.lt(x)` | compared, agrees | `lt scalar`, `lt shelf`, `lt missing` |
| Shelf | `lxor` | `s ^ other` | compared, agrees | `lxor shelf` |
| Shelf | `map` | `s.map(fn)` | not yet compared |  |
| Shelf | `matches` | `s.str.match(p)` | not yet compared |  |
| Shelf | `matmul` | `s.dot(other)` | compared, agrees | `matmul plain` |
| Shelf | `max` | `s.max()` | compared, agrees | `max` |
| Shelf | `mean` | `s.mean()` | compared, agrees | `mean` |
| Shelf | `median` | `s.median()` | compared, agrees | `median` |
| Shelf | `min` | `s.min()` | compared, agrees | `min` |
| Shelf | `mod` | `s.mod(x)` | compared, agrees | `mod scalar`, `mod shelf` |
| Shelf | `mode` | `s.mode()` | compared, agrees | `mode tied`, `mode single` |
| Shelf | `mul` | `s.mul(x)` | compared, agrees | `mul_scalar`, `mul scalar`, `mul shelf` |
| Shelf | `name` | `s.name` | not yet compared |  |
| Shelf | `named` | whether a name is attached; pandas keeps None for no name | no pandas equivalent |  |
| Shelf | `ncases` | `len(s)` | not yet compared |  |
| Shelf | `ndistinct` | `s.nunique()` | compared, agrees | `nunique`, `ndistinct dropnull`, `ndistinct keepnull` |
| Shelf | `ne` | `s.ne(x)` | compared, agrees | `ne scalar`, `ne shelf`, `ne missing` |
| Shelf | `nnan` | `np.isnan(s).sum()` | compared, agrees | `nnan plain` |
| Shelf | `nneginf` | `np.isneginf(s).sum()` | compared, agrees | `nneginf plain` |
| Shelf | `nnull` | `s.isna().sum()` | compared, agrees | `nnull plain` |
| Shelf | `normalize` | `s.str.normalize("NFC")` | not yet compared |  |
| Shelf | `notinf` | `~np.isinf(s)` | compared, agrees | `notinf plain` |
| Shelf | `notnan` | `~np.isnan(s)` | compared, agrees | `notnan plain` |
| Shelf | `notnull` | `s.notna()` | compared, agrees | `notnull plain` |
| Shelf | `nposinf` | `np.isposinf(s).sum()` | compared, agrees | `nposinf plain` |
| Shelf | `nt` | entry to the text accessor, compared under its own methods | no pandas equivalent |  |
| Shelf | `pad` | `s.str.pad(w)` | not yet compared |  |
| Shelf | `partition` | `s.str.partition(sep)` | not yet compared |  |
| Shelf | `percentiles` | `s.quantile([0.25, 0.5, 0.75])` | compared, agrees | `quantile`, `percentiles five` |
| Shelf | `plot` | drawing, not a value | no pandas equivalent |  |
| Shelf | `pow` | `s.pow(x)` | compared, agrees | `pow scalar`, `pow shelf` |
| Shelf | `prod` | `s.prod()` | compared, agrees | `prod plain` |
| Shelf | `ptype` | the payload family name; pandas has dtype | no pandas equivalent |  |
| Shelf | `put` | `s.mask(m, value)` | compared, agrees | `put shelf`, `put scalar`, `put null` |
| Shelf | `radd` | `s.radd(x)` | compared, agrees | `radd scalar` |
| Shelf | `rand` | `other & s` | compared, agrees | `rand shelf` |
| Shelf | `rank` | `s.rank()` | compared, agrees | `rank`, `rank lowest`, `rank highest`, `rank first`, `rank dense`, `rank descending`, `rank percentage`, `rank nulls_top`, `rank nulls_bottom` |
| Shelf | `rdiv` | `s.rdiv(x)` | compared, agrees | `rdiv scalar` |
| Shelf | `repeated` | `s.duplicated(keep=False)` | compared, agrees | `repeated plain` |
| Shelf | `replace` | `s.replace(a, b)` | compared, agrees | `replace number` |
| Shelf | `rfloordiv` | `s.rfloordiv(x)` | compared, agrees | `rfloordiv scalar` |
| Shelf | `rmod` | `s.rmod(x)` | compared, agrees | `rmod scalar` |
| Shelf | `rmul` | `s.rmul(x)` | compared, agrees | `rmul scalar` |
| Shelf | `ror` | `other | s` | compared, agrees | `ror shelf` |
| Shelf | `round` | `s.round(d)` | compared, agrees | `round zero`, `round two`, `round negative` |
| Shelf | `rpow` | `s.rpow(x)` | compared, agrees | `rpow scalar` |
| Shelf | `rstrip` | `s.str.rstrip()` | not yet compared |  |
| Shelf | `rsub` | `s.rsub(x)` | compared, agrees | `rsub scalar` |
| Shelf | `rtruediv` | `s.rtruediv(x)` | compared, agrees | `rtruediv scalar` |
| Shelf | `rxor` | `other ^ s` | compared, agrees | `rxor shelf` |
| Shelf | `sample` | random draw; two generators give different draws, so values are not comparable (the count and membership are checked in the tests) | no pandas equivalent |  |
| Shelf | `scan` | the engine behind cumsum, cumprod, cummax and cummin, which are compared one by one | no pandas equivalent |  |
| Shelf | `scribbelize` | conversion to another PlussMic type | no pandas equivalent |  |
| Shelf | `se` | `s.sem()` | compared, agrees | `se mean` |
| Shelf | `select` | `np.select(conditions, choices)` | not yet compared |  |
| Shelf | `shape` | `s.shape` | not yet compared |  |
| Shelf | `shift` | `s.shift(1)` | compared, agrees | `shift` |
| Shelf | `shuffle` | random permutation, same reason as sample | no pandas equivalent |  |
| Shelf | `size` | `s.size` | not yet compared |  |
| Shelf | `skew` | `s.skew()` | compared, agrees | `skew plain` |
| Shelf | `slice` | `s.iloc[a:b]` | compared, agrees | `slice plain` |
| Shelf | `sort` | entry to the sort accessor, compared under its own methods | no pandas equivalent |  |
| Shelf | `split` | `s.str.split(sep, expand=True)` | not yet compared |  |
| Shelf | `starts` | `s.str.startswith(x)` | not yet compared |  |
| Shelf | `std` | `s.std()` | compared, agrees | `std`, `std population`, `std ddof2` |
| Shelf | `strip` | `s.str.strip()` | not yet compared |  |
| Shelf | `sub` | `s.sub(x)` | compared, agrees | `sub scalar`, `sub shelf` |
| Shelf | `sum` | `s.sum()` | compared, agrees | `sum` |
| Shelf | `tail` | `s.tail(n)` | compared, agrees | `tail plain` |
| Shelf | `take` | `s.take(idx)` | compared, agrees | `take plain` |
| Shelf | `titlecase` | `s.str.title()` | not yet compared |  |
| Shelf | `tl` | entry to the calendar accessor, compared under its own methods | no pandas equivalent |  |
| Shelf | `to_string` | `s.to_string()` | not yet compared |  |
| Shelf | `top` | `s.nlargest(n)` | compared, agrees | `top plain` |
| Shelf | `transform` | `s.transform(fn)` | not yet compared |  |
| Shelf | `truediv` | `s.truediv(x)` | compared, agrees | `truediv scalar`, `truediv shelf` |
| Shelf | `ts` | entry to the time-series accessor, compared under its own methods | no pandas equivalent |  |
| Shelf | `unname` | `s.rename(None)` | not yet compared |  |
| Shelf | `upper` | `s.str.upper()` | not yet compared |  |
| Shelf | `value` | wraps the shelf as a scalar holder; no counterpart | no pandas equivalent |  |
| Shelf | `var` | `s.var()` | compared, agrees | `var`, `var population`, `var ddof2` |
| Shelf | `view` | `s.iloc[a:b]` | compared, agrees | `view plain` |
| Shelf | `weigh` | `s.rolling(n).apply(weighted mean)` | not yet compared |  |
| Shelf | `window` | `s.rolling(n).agg(op)` | not yet compared |  |
| DataFrame | `abs` | `df.abs()` | compared, agrees | `abs plain` |
| DataFrame | `add` | `df.add(x)` | compared, agrees | `add scalar`, `add frame` |
| DataFrame | `aggregate` | `df.agg(spec)` | not yet compared |  |
| DataFrame | `align` | `df.align(other)` | not yet compared |  |
| DataFrame | `all` | `df.all()` | compared, agrees | `all true` |
| DataFrame | `any` | `df.any()` | compared, agrees | `any mixed` |
| DataFrame | `arrange` | `df.sort_values(by)` | compared, agrees | `arrange frame`, `arrange frame_two`, `arrange frame_specs`, `arrange frame_nulls_first` |
| DataFrame | `assign` | `df.assign(...)` | not yet compared |  |
| DataFrame | `astype` | `df.astype(t)` | not yet compared |  |
| DataFrame | `bfill` | `df.bfill()` | compared, agrees | `bfill plain`, `bfill limit` |
| DataFrame | `bottom` | `df.nsmallest(n)` | compared, agrees | `bottom plain` |
| DataFrame | `bucketize` | `pd.cut(df, bins)` | not yet compared |  |
| DataFrame | `case_study` | entry to the case accessor, compared under its own methods | no pandas equivalent |  |
| DataFrame | `cast` | entry to the cast accessor, compared under its own methods | no pandas equivalent |  |
| DataFrame | `clip` | `df.clip(lo, hi)` | compared, agrees | `clip plain` |
| DataFrame | `combine` | `df.combine_first(other)` | not yet compared |  |
| DataFrame | `compare` | `df.ne(x)` | compared, agrees | `compare scalar` |
| DataFrame | `conform` | `df.reindex(columns=other.columns)` | not yet compared |  |
| DataFrame | `contingency` | `pd.crosstab(a, b)` | not yet compared |  |
| DataFrame | `copy` | `df.copy()` | not yet compared |  |
| DataFrame | `corr` | `df.corr()` | compared, agrees | `corr` |
| DataFrame | `corr_with` | `df.corrwith(other)` | compared, agrees | `corr_with pearson` |
| DataFrame | `count` | `df.count()` | compared, agrees | `count cases`, `count features` |
| DataFrame | `count_kinds` | counts missing, NaN and infinite cells per column; pandas has isna().sum() for missing only | no pandas equivalent |  |
| DataFrame | `covar` | `df.cov()` | compared, agrees | `covar ddof1`, `covar complete` |
| DataFrame | `csmax` | `df.idxmax()` | compared, agrees | `csmax cases` |
| DataFrame | `csmin` | `df.idxmin()` | compared, agrees | `csmin cases` |
| DataFrame | `cummax` | `df.cummax()` | compared, agrees | `cummax plain` |
| DataFrame | `cummin` | `df.cummin()` | compared, agrees | `cummin plain` |
| DataFrame | `cumprod` | `df.cumprod()` | compared, agrees | `cumprod plain` |
| DataFrame | `cumsum` | `df.cumsum()` | compared, agrees | `cumsum`, `cumsum keepnull` |
| DataFrame | `defined` | whether the handle owns data; pandas objects always do | no pandas equivalent |  |
| DataFrame | `describe` | `df.describe()` | compared, agrees | `describe plain` |
| DataFrame | `div` | `df.div(x)` | compared, agrees | `div scalar`, `div frame` |
| DataFrame | `drop` | `df.drop(columns=names)` | not yet compared |  |
| DataFrame | `drop_duplicates` | `df.drop_duplicates()` | compared, agrees | `drop_duplicates`, `drop_duplicates first`, `drop_duplicates last` |
| DataFrame | `dropinf` | `rows kept where ~np.isinf(df)` | compared, agrees | `dropinf any` |
| DataFrame | `dropinvalid` | `rows kept where neither missing nor infinite` | compared, agrees | `dropinvalid any` |
| DataFrame | `dropnan` | `rows kept where ~np.isnan(df)` | compared, agrees | `dropnan any`, `dropnan all` |
| DataFrame | `dropneginf` | `rows kept where ~np.isneginf(df)` | compared, agrees | `dropneginf any` |
| DataFrame | `dropnull` | `df.dropna()` | compared, agrees | `dropna`, `dropnull all`, `dropnull threshold`, `dropnull subset` |
| DataFrame | `dropposinf` | `rows kept where ~np.isposinf(df)` | compared, agrees | `dropposinf any` |
| DataFrame | `dtypes` | `df.dtypes` | not yet compared |  |
| DataFrame | `duplicated` | `df.duplicated()` | compared, agrees | `duplicated first`, `duplicated last` |
| DataFrame | `encode` | `pd.get_dummies(df[col])` | not yet compared |  |
| DataFrame | `eq` | `df.eq(x)` | compared, agrees | `eq scalar` |
| DataFrame | `equals` | `df.equals(other)` | not yet compared |  |
| DataFrame | `exp` | `np.exp(df)` | compared, agrees | `exp plain` |
| DataFrame | `extend` | `pd.concat([df, other])` | not yet compared |  |
| DataFrame | `factor` | `pd.factorize(df[col])` | not yet compared |  |
| DataFrame | `feataxis` | entry to the feature-name accessor, compared under its own methods | no pandas equivalent |  |
| DataFrame | `features` | `df.columns` | not yet compared |  |
| DataFrame | `ffill` | `df.ffill()` | compared, agrees | `ffill plain`, `ffill limit` |
| DataFrame | `fillinf` | `df.where(~np.isinf(df), v)` | compared, agrees | `fillinf plain` |
| DataFrame | `fillinvalid` | `df.where(~(df.isna() | np.isinf(df)), v)` | compared, agrees | `fillinvalid plain` |
| DataFrame | `fillnan` | `df.where(~np.isnan(df), v)` | compared, agrees | `fillnan plain` |
| DataFrame | `fillneginf` | `df.where(~np.isneginf(df), v)` | compared, agrees | `fillneginf plain` |
| DataFrame | `fillnull` | `df.fillna(0.0)` | compared, agrees | `fillna`, `fillnull features` |
| DataFrame | `fillnull_` | `df.fillna(0.0) assigned back, the in-place form` | not yet compared |  |
| DataFrame | `fillposinf` | `df.where(~np.isposinf(df), v)` | compared, agrees | `fillposinf plain` |
| DataFrame | `filter` | `df[mask]` | compared, agrees | `filter` |
| DataFrame | `floordiv` | `df.floordiv(x)` | compared, agrees | `floordiv scalar` |
| DataFrame | `flow` | applies a user function once to the whole object; pandas pipe is the same idea but there is no value to compare | no pandas equivalent |  |
| DataFrame | `fold` | applies a user function once to the whole object, like flow | no pandas equivalent |  |
| DataFrame | `freq` | `df.value_counts()` | compared, agrees | `freq plain` |
| DataFrame | `ge` | `df.ge(x)` | compared, agrees | `ge scalar` |
| DataFrame | `get` | `df.get(col)` | not yet compared |  |
| DataFrame | `group` | entry to the group accessor, compared under its own methods | no pandas equivalent | `group_sum` |
| DataFrame | `gt` | `df.gt(x)` | compared, agrees | `gt scalar`, `gt nonstrict` |
| DataFrame | `has` | `df.isin([v])` | not yet compared |  |
| DataFrame | `head` | `df.head(n)` | compared, agrees | `head plain` |
| DataFrame | `height` | `len(df)` | not yet compared |  |
| DataFrame | `info` | prints a summary to a stream, the layout differs by design | no pandas equivalent |  |
| DataFrame | `info_string` | the summary as text, the layout differs by design | no pandas equivalent |  |
| DataFrame | `insert` | `df.insert(i, name, values)` | not yet compared |  |
| DataFrame | `interp` | `df.interpolate()` | compared, agrees | `interp plain`, `interp limit` |
| DataFrame | `invalid` | `df.isna() | np.isinf(df)` | compared, agrees | `invalid plain` |
| DataFrame | `isinf` | `np.isinf(df)` | compared, agrees | `isinf plain` |
| DataFrame | `isnan` | `np.isnan(df)` | compared, agrees | `isnan plain` |
| DataFrame | `isneginf` | `np.isneginf(df)` | compared, agrees | `isneginf plain` |
| DataFrame | `isnull` | `df.isna()` | compared, agrees | `isnull plain` |
| DataFrame | `isposinf` | `np.isposinf(df)` | compared, agrees | `isposinf plain` |
| DataFrame | `join` | `df.join(other, rsuffix="_right")` | not yet compared |  |
| DataFrame | `kindelize` | conversion to another PlussMic type | no pandas equivalent |  |
| DataFrame | `kurtosis` | `df.kurt()` | compared, agrees | `kurtosis cases` |
| DataFrame | `labels` | entry to the label accessor, compared under its own methods | no pandas equivalent |  |
| DataFrame | `land` | `df & other` | compared, agrees | `land frame` |
| DataFrame | `le` | `df.le(x)` | compared, agrees | `le scalar` |
| DataFrame | `length` | `df.size` | not yet compared |  |
| DataFrame | `lengthen` | `df.melt(id_vars=ids)` | not yet compared |  |
| DataFrame | `load` | `pd.read_csv(path)` | not yet compared |  |
| DataFrame | `load_csv` | `pd.read_csv(path)` | not yet compared |  |
| DataFrame | `load_excel` | `pd.read_excel(path)` | not yet compared |  |
| DataFrame | `load_json` | `pd.read_json(path)` | not yet compared |  |
| DataFrame | `load_parquet` | `pd.read_parquet(path)` | not yet compared |  |
| DataFrame | `load_txt` | `pd.read_csv(path, sep=...)` | not yet compared |  |
| DataFrame | `log` | `np.log(df)` | compared, agrees | `log plain` |
| DataFrame | `lor` | `df | other` | compared, agrees | `lor frame` |
| DataFrame | `lt` | `df.lt(x)` | compared, agrees | `lt scalar`, `lt nonstrict` |
| DataFrame | `lxor` | `df ^ other` | compared, agrees | `lxor frame` |
| DataFrame | `map` | `df.map(fn)` | not yet compared |  |
| DataFrame | `mask` | `df.mask(m)` | compared, agrees | `mask plain` |
| DataFrame | `match` | `df.align(other)` | not yet compared |  |
| DataFrame | `matmul` | `df.dot(other)` | compared, agrees | `matmul plain` |
| DataFrame | `matrix` | `df.to_numpy()` | not yet compared |  |
| DataFrame | `max` | `df.max()` | compared, agrees | `max cases`, `max features` |
| DataFrame | `mean` | `df.mean()` | compared, agrees | `mean`, `mean cases`, `mean features`, `mean keepnull` |
| DataFrame | `median` | `df.median()` | compared, agrees | `median cases`, `median features` |
| DataFrame | `min` | `df.min()` | compared, agrees | `min cases`, `min features` |
| DataFrame | `mod` | `df.mod(x)` | compared, agrees | `mod scalar` |
| DataFrame | `mode` | `df.mode()` | compared, agrees | `mode single` |
| DataFrame | `mul` | `df.mul(x)` | compared, agrees | `mul scalar`, `mul frame` |
| DataFrame | `ncases` | `len(df)` | not yet compared |  |
| DataFrame | `ndistinct` | `df.nunique()` | compared, agrees | `ndistinct cases` |
| DataFrame | `ne` | `df.ne(x)` | compared, agrees | `ne scalar` |
| DataFrame | `nfeatures` | `df.shape[1]` | not yet compared |  |
| DataFrame | `notinf` | `~np.isinf(df)` | compared, agrees | `notinf plain` |
| DataFrame | `notnan` | `~np.isnan(df)` | compared, agrees | `notnan plain` |
| DataFrame | `notnull` | `df.notna()` | compared, agrees | `notnull plain` |
| DataFrame | `nt` | entry to the text accessor, compared under its own methods | no pandas equivalent |  |
| DataFrame | `observe` | `df.iloc[row]` | not yet compared |  |
| DataFrame | `percentiles` | `df.quantile([0.25, 0.5, 0.75])` | compared, agrees | `percentiles five` |
| DataFrame | `pivot` | `df.pivot(index=a, columns=b, values=v)` | not yet compared |  |
| DataFrame | `pivot_table` | `df.pivot_table(index=a, columns=b, values=v, aggfunc=f)` | not yet compared |  |
| DataFrame | `place` | moves a column next to another column; pandas has insert and reindex but no single call | no pandas equivalent |  |
| DataFrame | `plot` | drawing, not a value | no pandas equivalent |  |
| DataFrame | `plot3d` | drawing, not a value | no pandas equivalent |  |
| DataFrame | `pow` | `df.pow(x)` | compared, agrees | `pow scalar` |
| DataFrame | `prod` | `df.prod()` | compared, agrees | `prod cases`, `prod features` |
| DataFrame | `ptypes` | payload family per column; pandas has dtypes | no pandas equivalent |  |
| DataFrame | `put` | `df.mask(m, value)` | compared, agrees | `put shelf`, `put scalar` |
| DataFrame | `put_` | `df.loc[mask, col] = value` | not yet compared |  |
| DataFrame | `query` | `df.query(expr)` | not yet compared |  |
| DataFrame | `radd` | `df.radd(x)` | compared, agrees | `radd scalar` |
| DataFrame | `rand` | `other & df` | compared, agrees | `rand frame` |
| DataFrame | `rank` | `df.rank()` | compared, agrees | `rank`, `rank lowest`, `rank dense`, `rank descending`, `rank percentage`, `rank nulls_top` |
| DataFrame | `rdiv` | `df.rdiv(x)` | compared, agrees | `rdiv scalar` |
| DataFrame | `rename` | `df.rename(...)` | not yet compared |  |
| DataFrame | `rename_` | `df.rename(...) assigned back, the in-place form` | not yet compared |  |
| DataFrame | `reorder` | `df.reindex(columns=names)` | not yet compared |  |
| DataFrame | `repeated` | `df.duplicated(keep=False)` | compared, agrees | `repeated plain` |
| DataFrame | `replace` | `df.replace(a, b)` | compared, agrees | `replace number` |
| DataFrame | `reshuffle` | random permutation, same reason as sample | no pandas equivalent |  |
| DataFrame | `rfloordiv` | `df.rfloordiv(x)` | compared, agrees | `rfloordiv scalar` |
| DataFrame | `rmod` | `df.rmod(x)` | compared, agrees | `rmod scalar` |
| DataFrame | `rmul` | `df.rmul(x)` | compared, agrees | `rmul scalar` |
| DataFrame | `ror` | `other | df` | compared, agrees | `ror frame` |
| DataFrame | `round` | `df.round(d)` | compared, agrees | `round zero`, `round two` |
| DataFrame | `rpow` | `df.rpow(x)` | compared, agrees | `rpow scalar` |
| DataFrame | `rsub` | `df.rsub(x)` | compared, agrees | `rsub scalar` |
| DataFrame | `rtruediv` | `df.rtruediv(x)` | compared, agrees | `rtruediv scalar` |
| DataFrame | `rxor` | `other ^ df` | compared, agrees | `rxor frame` |
| DataFrame | `sample` | random draw; two generators give different draws, so values are not comparable (the count and membership are checked in the tests) | no pandas equivalent |  |
| DataFrame | `save_as` | `df.to_csv(path)` | not yet compared |  |
| DataFrame | `save_csv` | `df.to_csv(path)` | not yet compared |  |
| DataFrame | `save_excel` | `df.to_excel(path)` | not yet compared |  |
| DataFrame | `save_json` | `df.to_json(path)` | not yet compared |  |
| DataFrame | `save_parquet` | `df.to_parquet(path)` | not yet compared |  |
| DataFrame | `save_txt` | `df.to_csv(path, sep=...)` | not yet compared |  |
| DataFrame | `scan` | the engine behind cumsum, cumprod, cummax and cummin, which are compared one by one | no pandas equivalent |  |
| DataFrame | `scribbelize` | conversion to another PlussMic type | no pandas equivalent |  |
| DataFrame | `se` | `df.sem()` | compared, agrees | `se cases`, `se features` |
| DataFrame | `select` | `np.select(conditions, choices)` | not yet compared |  |
| DataFrame | `set` | `df[name] = values` | not yet compared |  |
| DataFrame | `set_` | `df[name] = values` | not yet compared |  |
| DataFrame | `shape` | `df.shape` | not yet compared |  |
| DataFrame | `shift` | `df.shift(1)` | compared, agrees | `shift` |
| DataFrame | `show` | prints the rendered table, the layout differs by design | no pandas equivalent |  |
| DataFrame | `shownull` | shows the rows or columns that hold missing cells; pandas needs isna().any() and a selection | no pandas equivalent |  |
| DataFrame | `shuffle` | random permutation, same reason as sample | no pandas equivalent |  |
| DataFrame | `skew` | `df.skew()` | compared, agrees | `skew cases` |
| DataFrame | `slice` | `df.iloc[a:b]` | compared, agrees | `slice plain` |
| DataFrame | `sort` | entry to the sort accessor, compared under its own methods | no pandas equivalent | `sort`, `sort plain`, `sort descending`, `sort ties`, `sort ties_descending`, `sort nulls_last`, `sort ascending`, `sort nulls_first`, `sort descending_nulls_first`, `sort two_keys`, `sort two_keys_descending`, `sort then`, `sort then_descending`, `sort head`, `sort tail`, `sort two_keys_head`, `sort text`, `sort text_descending` |
| DataFrame | `split` | random train and test split; the draw differs between generators | no pandas equivalent |  |
| DataFrame | `sql` | runs SQL on the frame; pandas needs a separate SQL engine | no pandas equivalent |  |
| DataFrame | `stack` | `df.stack()` | not yet compared |  |
| DataFrame | `std` | `df.std()` | compared, agrees | `std`, `std cases`, `std features`, `std ddof0` |
| DataFrame | `sub` | `df.sub(x)` | compared, agrees | `sub scalar`, `sub frame` |
| DataFrame | `sum` | `df.sum()` | compared, agrees | `sum`, `sum cases`, `sum features`, `sum keepnull` |
| DataFrame | `tail` | `df.tail(n)` | compared, agrees | `tail plain` |
| DataFrame | `take` | `df.take(idx)` | compared, agrees | `take plain` |
| DataFrame | `tally` | `df.value_counts()` | not yet compared |  |
| DataFrame | `title` | a display title; pandas has none | no pandas equivalent |  |
| DataFrame | `title_` | a display title; pandas has none | no pandas equivalent |  |
| DataFrame | `tl` | entry to the calendar accessor, compared under its own methods | no pandas equivalent |  |
| DataFrame | `to_string` | `df.to_string()` | not yet compared |  |
| DataFrame | `top` | `df.nlargest(n)` | compared, agrees | `top plain` |
| DataFrame | `transform` | `df.transform(fn)` | not yet compared |  |
| DataFrame | `transpose` | `df.T` | not yet compared |  |
| DataFrame | `truediv` | `df.truediv(x)` | compared, agrees | `truediv scalar` |
| DataFrame | `ts` | entry to the time-series accessor, compared under its own methods | no pandas equivalent |  |
| DataFrame | `unify` | `df.merge(other, left_on=a, right_on=b, how=h)` | compared, agrees | `merge` |
| DataFrame | `unsqueeze` | wraps the frame in an Atlas, a PlussMic type | no pandas equivalent |  |
| DataFrame | `unstack` | `df.unstack(level)` | not yet compared |  |
| DataFrame | `update` | `df.update(other)` | not yet compared |  |
| DataFrame | `var` | `df.var()` | compared, agrees | `var cases`, `var features`, `var ddof0` |
| DataFrame | `view` | `df.iloc[a:b]` | compared, agrees | `view plain` |
| DataFrame | `where` | `df[mask]` | not yet compared |  |
| DataFrame | `width` | `df.shape[1]` | not yet compared |  |
| DataFrame | `zoom` | `df.iloc[r0:r1, c0:c1]` | not yet compared |  |
| Shelf text | `casefold` | `s.str.casefold()` | compared, agrees | `casefold plain` |
| Shelf text | `chars` | `s.str.slice(a, b, c)` | compared, agrees | `chars window`, `chars tail`, `chars step` |
| Shelf text | `count` | `s.str.count(p)` | compared, agrees | `count literal`, `count regex` |
| Shelf text | `encode` | base64 and hex text encodings; pandas str.encode gives bytes, not the same text | no pandas equivalent | `encode base64` |
| Shelf text | `ends` | `s.str.endswith(x)` | compared, agrees | `ends plain` |
| Shelf text | `extract` | `s.str.extract(p)` | compared, agrees | `extract plain` |
| Shelf text | `findall` | `s.str.findall(p)` | compared, agrees | `findall plain` |
| Shelf text | `fullmatch` | `s.str.fullmatch(p)` | compared, agrees | `fullmatch plain` |
| Shelf text | `has` | `s.str.contains(p)` | compared, agrees | `has literal`, `has ignorecase`, `has regex` |
| Shelf text | `indicate` | `s.str.get_dummies(sep)` | compared, agrees | `indicate plain` |
| Shelf text | `length` | `s.str.len()` | compared, agrees | `length plain` |
| Shelf text | `lower` | `s.str.lower()` | compared, agrees | `lower plain` |
| Shelf text | `lstrip` | `s.str.lstrip()` | compared, agrees | `lstrip plain`, `lstrip chars` |
| Shelf text | `matches` | `s.str.match(p)` | compared, agrees | `matches search`, `matches full` |
| Shelf text | `normalize` | `s.str.normalize(form)` | compared, agrees | `normalize nfc`, `normalize nfd`, `normalize nfkc`, `normalize nfkd` |
| Shelf text | `pad` | `s.str.pad(w)` | compared, agrees | `pad left`, `pad right`, `pad center` |
| Shelf text | `partition` | `s.str.partition(sep)` | compared, agrees | `partition plain` |
| Shelf text | `replace` | `s.str.replace(a, b)` | compared, agrees | `replace literal`, `replace regex` |
| Shelf text | `rstrip` | `s.str.rstrip()` | compared, agrees | `rstrip plain`, `rstrip chars` |
| Shelf text | `split` | `s.str.split(sep, expand=True)` | compared, agrees | `split delimiter`, `split limit`, `split regex` |
| Shelf text | `starts` | `s.str.startswith(x)` | compared, agrees | `starts plain` |
| Shelf text | `strip` | `s.str.strip()` | compared, agrees | `strip plain`, `strip chars` |
| Shelf text | `titlecase` | `s.str.title()` | compared, agrees | `titlecase plain` |
| Shelf text | `upper` | `s.str.upper()` | compared, agrees | `upper plain` |
| DataFrame text | `casefold` | `df.str.casefold()` | compared, agrees | `casefold plain` |
| DataFrame text | `chars` | `df.str.slice(a, b, c)` | compared, agrees | `chars window` |
| DataFrame text | `count` | `df.str.count(p)` | compared, agrees | `count literal` |
| DataFrame text | `encode` | base64 and hex text encodings; pandas str.encode gives bytes, not the same text | no pandas equivalent | `encode base64` |
| DataFrame text | `ends` | `df.str.endswith(x)` | compared, agrees | `ends plain` |
| DataFrame text | `extract` | `df.str.extract(p)` | not yet compared |  |
| DataFrame text | `findall` | `df.str.findall(p)` | not yet compared |  |
| DataFrame text | `fullmatch` | `df.str.fullmatch(p)` | not yet compared |  |
| DataFrame text | `has` | `df.str.contains(p)` | compared, agrees | `has literal` |
| DataFrame text | `indicate` | `df.str.get_dummies(sep)` | not yet compared |  |
| DataFrame text | `length` | `df.str.len()` | compared, agrees | `length plain` |
| DataFrame text | `lower` | `df.str.lower()` | compared, agrees | `lower plain` |
| DataFrame text | `lstrip` | `df.str.lstrip()` | compared, agrees | `lstrip plain` |
| DataFrame text | `matches` | `df.str.match(p)` | not yet compared |  |
| DataFrame text | `normalize` | `df.str.normalize(form)` | compared, agrees | `normalize nfd` |
| DataFrame text | `pad` | `df.str.pad(w)` | compared, agrees | `pad left` |
| DataFrame text | `partition` | `df.str.partition(sep)` | not yet compared |  |
| DataFrame text | `replace` | `df.str.replace(a, b)` | compared, agrees | `replace literal` |
| DataFrame text | `rstrip` | `df.str.rstrip()` | compared, agrees | `rstrip plain` |
| DataFrame text | `split` | `df.str.split(sep, expand=True)` | not yet compared |  |
| DataFrame text | `starts` | `df.str.startswith(x)` | compared, agrees | `starts plain` |
| DataFrame text | `strip` | `df.str.strip()` | compared, agrees | `strip plain` |
| DataFrame text | `titlecase` | `df.str.title()` | compared, agrees | `titlecase plain` |
| DataFrame text | `upper` | `df.str.upper()` | compared, agrees | `upper plain` |
| Shelf calendar | `ceil` | `s.dt.ceil(f)` | compared, agrees | `ceil hour`, `ceil day` |
| Shelf calendar | `date` | `s.dt.normalize()` | compared, agrees | `date plain` |
| Shelf calendar | `day` | `s.dt.day` | compared, agrees | `day plain` |
| Shelf calendar | `epoch` | `s.astype("int64")` | compared, agrees | `epoch seconds`, `epoch millis`, `epoch days` |
| Shelf calendar | `floor` | `s.dt.floor(f)` | compared, agrees | `floor hour`, `floor day` |
| Shelf calendar | `fmt` | `s.dt.strftime(f)` | compared, agrees | `fmt plain` |
| Shelf calendar | `hour` | `s.dt.hour` | compared, agrees | `hour plain` |
| Shelf calendar | `isnat` | `s.isna()` | compared, agrees | `isnat plain` |
| Shelf calendar | `iso` | `s.dt.isocalendar()` | compared, agrees | `iso plain` |
| Shelf calendar | `leap` | `s.dt.is_leap_year` | compared, agrees | `leap plain` |
| Shelf calendar | `localize` | `s.dt.tz_localize(z)` | not yet compared |  |
| Shelf calendar | `minute` | `s.dt.minute` | compared, agrees | `minute plain` |
| Shelf calendar | `month` | `s.dt.month` | compared, agrees | `month plain` |
| Shelf calendar | `month_end` | `s.dt.is_month_end` | compared, agrees | `month_end plain` |
| Shelf calendar | `month_name` | `s.dt.month_name()` | compared, agrees | `month_name plain` |
| Shelf calendar | `month_start` | `s.dt.is_month_start` | compared, agrees | `month_start plain` |
| Shelf calendar | `period` | `s.dt.to_period(f)` | compared, agrees | `period month`, `period year` |
| Shelf calendar | `quarter` | `s.dt.quarter` | compared, agrees | `quarter plain` |
| Shelf calendar | `round` | `s.dt.round(f)` | compared, agrees | `round hour`, `round day` |
| Shelf calendar | `second` | `s.dt.second` | compared, agrees | `second plain` |
| Shelf calendar | `shift` | `o + pd.Timedelta(d)` | compared, agrees | `shift days`, `shift months`, `shift years`, `shift hours` |
| Shelf calendar | `span` | `s.max() - s.min()` | compared, agrees | `span days`, `span seconds` |
| Shelf calendar | `time` | `s.dt.time` | compared, agrees | `time plain` |
| Shelf calendar | `tz` | `s.dt.tz_convert(z)` | compared, agrees | `tz hour`, `tz date` |
| Shelf calendar | `utc` | `s.dt.tz_convert("UTC")` | compared, agrees | `utc hour` |
| Shelf calendar | `valid` | `s.notna()` | compared, agrees | `valid plain` |
| Shelf calendar | `week` | `s.dt.isocalendar().week` | compared, agrees | `week plain` |
| Shelf calendar | `weekday` | `s.dt.weekday` | compared, agrees | `weekday plain` |
| Shelf calendar | `weekday_name` | `s.dt.day_name()` | compared, agrees | `weekday_name plain` |
| Shelf calendar | `weekend` | `s.dt.weekday >= 5` | compared, agrees | `weekend plain` |
| Shelf calendar | `year` | `s.dt.year` | compared, agrees | `year plain` |
| Shelf calendar | `yearday` | `s.dt.dayofyear` | compared, agrees | `yearday plain` |
| DataFrame calendar | `ceil` | `df.dt.ceil(f)` | not yet compared |  |
| DataFrame calendar | `date` | `df.dt.normalize()` | not yet compared |  |
| DataFrame calendar | `day` | `df.dt.day` | not yet compared |  |
| DataFrame calendar | `epoch` | `df.astype("int64")` | compared, agrees | `epoch seconds` |
| DataFrame calendar | `floor` | `df.dt.floor(f)` | compared, agrees | `floor hour` |
| DataFrame calendar | `fmt` | `df.dt.strftime(f)` | compared, agrees | `fmt plain` |
| DataFrame calendar | `hour` | `df.dt.hour` | not yet compared |  |
| DataFrame calendar | `isnat` | `df.isna()` | not yet compared |  |
| DataFrame calendar | `iso` | `df.dt.isocalendar()` | not yet compared |  |
| DataFrame calendar | `leap` | `df.dt.is_leap_year` | not yet compared |  |
| DataFrame calendar | `localize` | `df.dt.tz_localize(z)` | not yet compared |  |
| DataFrame calendar | `minute` | `df.dt.minute` | not yet compared |  |
| DataFrame calendar | `month` | `df.dt.month` | compared, agrees | `month plain` |
| DataFrame calendar | `month_end` | `df.dt.is_month_end` | not yet compared |  |
| DataFrame calendar | `month_name` | `df.dt.month_name()` | not yet compared |  |
| DataFrame calendar | `month_start` | `df.dt.is_month_start` | not yet compared |  |
| DataFrame calendar | `period` | `df.dt.to_period(f)` | not yet compared |  |
| DataFrame calendar | `quarter` | `df.dt.quarter` | not yet compared |  |
| DataFrame calendar | `round` | `df.dt.round(f)` | not yet compared |  |
| DataFrame calendar | `second` | `df.dt.second` | not yet compared |  |
| DataFrame calendar | `shift` | `o + pd.Timedelta(d)` | compared, agrees | `shift days` |
| DataFrame calendar | `span` | `df.max() - df.min()` | not yet compared |  |
| DataFrame calendar | `time` | `df.dt.time` | not yet compared |  |
| DataFrame calendar | `tz` | `df.dt.tz_convert(z)` | not yet compared |  |
| DataFrame calendar | `utc` | `df.dt.tz_convert("UTC")` | not yet compared |  |
| DataFrame calendar | `valid` | `df.notna()` | not yet compared |  |
| DataFrame calendar | `week` | `df.dt.isocalendar().week` | not yet compared |  |
| DataFrame calendar | `weekday` | `df.dt.weekday` | compared, agrees | `weekday plain` |
| DataFrame calendar | `weekday_name` | `df.dt.day_name()` | not yet compared |  |
| DataFrame calendar | `weekend` | `df.dt.weekday >= 5` | not yet compared |  |
| DataFrame calendar | `year` | `df.dt.year` | compared, agrees | `year plain` |
| DataFrame calendar | `yearday` | `df.dt.dayofyear` | not yet compared |  |
| Shelf time series | `add` | `s1.add(o2)` | not yet compared |  |
| Shelf time series | `align_to` | `s.reindex(target, method=m)` | not yet compared |  |
| Shelf time series | `calendar` | builds year, month, day, hour and weekday columns from the axis in one call; pandas gives each with .dt | no pandas equivalent |  |
| Shelf time series | `diff` | `s.diff()` | compared, agrees | `diff` |
| Shelf time series | `div` | `s1.div(o2)` | not yet compared |  |
| Shelf time series | `eq` | `s1.eq(o2)` | not yet compared |  |
| Shelf time series | `ewm` | `s.ewm(alpha=a).mean()` | compared, agrees | `ewm_mean` |
| Shelf time series | `expanding` | `s.expanding().mean()` | not yet compared |  |
| Shelf time series | `fill_gaps` | `s.asfreq(f).ffill()` | not yet compared |  |
| Shelf time series | `ge` | `s1.ge(o2)` | not yet compared |  |
| Shelf time series | `grouped` | time-series operations inside groups; pandas does this with groupby plus rolling | no pandas equivalent |  |
| Shelf time series | `gt` | `s1.gt(o2)` | not yet compared |  |
| Shelf time series | `lag` | `s.shift(k)` | not yet compared |  |
| Shelf time series | `lag_block` | several lags as columns in one call; pandas needs shift in a loop | no pandas equivalent |  |
| Shelf time series | `le` | `s1.le(o2)` | not yet compared |  |
| Shelf time series | `lead` | `s.shift(-k)` | not yet compared |  |
| Shelf time series | `log_returns` | `np.log(o).diff()` | not yet compared |  |
| Shelf time series | `lt` | `s1.lt(o2)` | not yet compared |  |
| Shelf time series | `mul` | `s1.mul(o2)` | not yet compared |  |
| Shelf time series | `ne` | `s1.ne(o2)` | not yet compared |  |
| Shelf time series | `resample` | `s.resample(f).agg(op)` | not yet compared |  |
| Shelf time series | `returns` | `s.pct_change()` | not yet compared |  |
| Shelf time series | `rolling` | `s.rolling(n).mean()` | compared, agrees | `rolling_mean` |
| Shelf time series | `rolling_block` | several windows and statistics as columns in one call; pandas needs rolling in a loop | no pandas equivalent |  |
| Shelf time series | `sort` | `s.sort_index()` | not yet compared |  |
| Shelf time series | `sub` | `s1.sub(o2)` | not yet compared |  |
| Shelf time series | `timed` | runs a function on the series with its axis attached; no counterpart | no pandas equivalent |  |
| Shelf time series | `zscore_rolling` | `(o - s.rolling(n).mean()) / s.rolling(n).std()` | not yet compared |  |
| DataFrame time series | `add` | `df1.add(o2)` | not yet compared |  |
| DataFrame time series | `align_to` | `df.reindex(target, method=m)` | not yet compared |  |
| DataFrame time series | `asfreq` | `df.asfreq(f)` | not yet compared |  |
| DataFrame time series | `bounded` | window with per-row bounds given by a function; pandas has no equivalent | no pandas equivalent |  |
| DataFrame time series | `calendar` | builds year, month, day, hour and weekday columns from the axis in one call; pandas gives each with .dt | no pandas equivalent |  |
| DataFrame time series | `diff` | `df.diff()` | not yet compared |  |
| DataFrame time series | `div` | `df1.div(o2)` | not yet compared |  |
| DataFrame time series | `eq` | `df1.eq(o2)` | not yet compared |  |
| DataFrame time series | `ewm` | `df.ewm(alpha=a).mean()` | not yet compared |  |
| DataFrame time series | `expanding` | `df.expanding().mean()` | not yet compared |  |
| DataFrame time series | `fill_gaps` | `df.asfreq(f).ffill()` | not yet compared |  |
| DataFrame time series | `ge` | `df1.ge(o2)` | not yet compared |  |
| DataFrame time series | `grouped` | time-series operations inside groups; pandas does this with groupby plus rolling | no pandas equivalent |  |
| DataFrame time series | `gt` | `df1.gt(o2)` | not yet compared |  |
| DataFrame time series | `insert_gaps` | `df.asfreq(f)` | not yet compared |  |
| DataFrame time series | `lag` | `df.shift(k)` | not yet compared |  |
| DataFrame time series | `lag_block` | several lags as columns in one call; pandas needs shift in a loop | no pandas equivalent |  |
| DataFrame time series | `le` | `df1.le(o2)` | not yet compared |  |
| DataFrame time series | `lead` | `df.shift(-k)` | not yet compared |  |
| DataFrame time series | `log_returns` | `np.log(o).diff()` | not yet compared |  |
| DataFrame time series | `lt` | `df1.lt(o2)` | not yet compared |  |
| DataFrame time series | `mul` | `df1.mul(o2)` | not yet compared |  |
| DataFrame time series | `ne` | `df1.ne(o2)` | not yet compared |  |
| DataFrame time series | `resample` | `df.resample(f).agg(op)` | not yet compared |  |
| DataFrame time series | `returns` | `df.pct_change()` | not yet compared |  |
| DataFrame time series | `rolling` | `df.rolling(n).mean()` | not yet compared |  |
| DataFrame time series | `rolling_block` | several windows and statistics as columns in one call; pandas needs rolling in a loop | no pandas equivalent |  |
| DataFrame time series | `sort` | `df.sort_index()` | not yet compared |  |
| DataFrame time series | `sub` | `df1.sub(o2)` | not yet compared |  |
| DataFrame time series | `timed` | runs a function on the series with its axis attached; no counterpart | no pandas equivalent |  |
| DataFrame time series | `weigh` | `df.rolling(n).apply(weighted mean)` | not yet compared |  |
| DataFrame time series | `window` | `df.rolling(n).agg(op)` | not yet compared |  |
| DataFrame time series | `zscore_rolling` | `(o - df.rolling(n).mean()) / df.rolling(n).std()` | not yet compared |  |
| DataFrame resample | `asfreq` | `df.resample(f).asfreq()` | not yet compared |  |
| DataFrame resample | `bfill` | `df.resample(f).bfill()` | not yet compared |  |
| DataFrame resample | `count` | `df.resample(f).count()` | not yet compared |  |
| DataFrame resample | `ffill` | `df.resample(f).ffill()` | not yet compared |  |
| DataFrame resample | `first` | `df.resample(f).first()` | not yet compared |  |
| DataFrame resample | `last` | `df.resample(f).last()` | not yet compared |  |
| DataFrame resample | `max` | `df.resample(f).max()` | not yet compared |  |
| DataFrame resample | `mean` | `df.resample(f).mean()` | not yet compared |  |
| DataFrame resample | `min` | `df.resample(f).min()` | not yet compared |  |
| DataFrame resample | `nearest` | `df.resample(f).nearest()` | not yet compared |  |
| DataFrame resample | `sum` | `df.resample(f).sum()` | not yet compared |  |
| DataFrame window | `count` | `df.rolling(w).count()` | not yet compared |  |
| DataFrame window | `max` | `df.rolling(w).max()` | not yet compared |  |
| DataFrame window | `mean` | `df.rolling(w).mean()` | not yet compared |  |
| DataFrame window | `min` | `df.rolling(w).min()` | not yet compared |  |
| DataFrame window | `sum` | `df.rolling(w).sum()` | not yet compared |  |
| Shelf group | `agg` | `s.groupby(k).agg(spec)` | compared, agrees | `agg specs` |
| Shelf group | `by` | `s.groupby(k)` | not yet compared |  |
| Shelf group | `count` | `s.groupby(k).count()` | compared, agrees | `count plain` |
| Shelf group | `filter` | `s.groupby(k).filter(fn)` | compared, agrees | `filter groups` |
| Shelf group | `max` | `s.groupby(k).max()` | compared, agrees | `max plain` |
| Shelf group | `mean` | `s.groupby(k).mean()` | compared, agrees | `mean plain` |
| Shelf group | `median` | `s.groupby(k).median()` | compared, agrees | `median plain` |
| Shelf group | `min` | `s.groupby(k).min()` | compared, agrees | `min plain` |
| Shelf group | `mode` | `s.groupby(k).agg(lambda x: x.mode())` | compared, agrees | `mode plain` |
| Shelf group | `ndistinct` | `s.groupby(k).nunique()` | compared, agrees | `ndistinct plain` |
| Shelf group | `std` | `s.groupby(k).std()` | compared, agrees | `std plain` |
| Shelf group | `sum` | `s.groupby(k).sum()` | compared, agrees | `sum plain` |
| Shelf group | `transform` | `s.groupby(k).transform(fn)` | compared, agrees | `transform op`, `transform specs` |
| Shelf group | `var` | `s.groupby(k).var()` | compared, agrees | `var plain` |
| DataFrame group | `agg` | `df.groupby(k).agg(spec)` | compared, agrees | `agg specs` |
| DataFrame group | `by` | `df.groupby(k)` | compared, agrees | `group_sum` |
| DataFrame group | `count` | `df.groupby(k).count()` | compared, agrees | `group_count`, `count plain` |
| DataFrame group | `filter` | `df.groupby(k).filter(fn)` | compared, agrees | `filter groups` |
| DataFrame group | `max` | `df.groupby(k).max()` | compared, agrees | `max plain` |
| DataFrame group | `mean` | `df.groupby(k).mean()` | compared, agrees | `group_mean`, `mean plain`, `mean sorted` |
| DataFrame group | `median` | `df.groupby(k).median()` | compared, agrees | `median plain` |
| DataFrame group | `min` | `df.groupby(k).min()` | compared, agrees | `min plain` |
| DataFrame group | `mode` | `df.groupby(k).agg(lambda x: x.mode())` | compared, agrees | `mode plain` |
| DataFrame group | `mode_ties` | `df.groupby(k).agg(lambda x: x.mode())` | compared, agrees | `mode_ties plain` |
| DataFrame group | `ndistinct` | `df.groupby(k).nunique()` | compared, agrees | `ndistinct plain` |
| DataFrame group | `std` | `df.groupby(k).std()` | compared, agrees | `std plain` |
| DataFrame group | `sum` | `df.groupby(k).sum()` | compared, agrees | `group_sum`, `sum plain`, `sum two_keys`, `sum keepnull`, `sum dropnull` |
| DataFrame group | `transform` | `df.groupby(k).transform(fn)` | compared, agrees | `transform specs` |
| DataFrame group | `var` | `df.groupby(k).var()` | compared, agrees | `var plain` |
| DataFrame group | `yield` | returns the grouped result as a frame; pandas returns it from each aggregation | no pandas equivalent |  |
| Shelf sort | `asc` | `s.sort_values(ascending=True)` | not yet compared |  |
| Shelf sort | `desc` | `s.sort_values(ascending=False)` | not yet compared |  |
| Shelf sort | `done` | ends the sort plan and returns the result; pandas sorts in one call | no pandas equivalent |  |
| DataFrame sort | `asc` | `df.sort_values(ascending=True)` | compared, agrees | `sort ascending` |
| DataFrame sort | `by` | `df.sort_values(by)` | compared, agrees | `sort`, `order plain`, `order ties`, `order nulls_first`, `order two_keys`, `sort plain`, `sort descending`, `sort ties`, `sort ties_descending`, `sort nulls_last`, `sort ascending`, `sort nulls_first`, `sort descending_nulls_first`, `sort two_keys`, `sort two_keys_descending`, `sort then`, `sort then_descending`, `sort head`, `sort tail`, `sort two_keys_head`, `sort text`, `sort text_descending` |
| DataFrame sort | `desc` | `df.sort_values(ascending=False)` | compared, agrees | `sort descending`, `sort ties_descending`, `sort descending_nulls_first`, `sort two_keys_descending`, `sort then_descending`, `sort text_descending` |
| DataFrame sort | `head` | `df.sort_values(by).head(n)` | compared, agrees | `sort head`, `sort two_keys_head` |
| DataFrame sort | `nulls_first` | `df.sort_values(na_position="first")` | compared, agrees | `order nulls_first`, `sort nulls_first`, `sort descending_nulls_first` |
| DataFrame sort | `nulls_last` | `df.sort_values(na_position="last")` | compared, agrees | `sort nulls_last` |
| DataFrame sort | `order` | `df.sort_values(by, ascending=list)` | compared, agrees | `order plain`, `order ties`, `order nulls_first`, `order two_keys` |
| DataFrame sort | `tail` | `df.sort_values(by).tail(n)` | compared, agrees | `sort tail` |
| DataFrame sort | `then` | `df.sort_values([a, b])` | compared, agrees | `sort then`, `sort then_descending` |
| DataFrame sort | `within` | `df.groupby(k).apply(sort)` | not yet compared |  |
| DataFrame sort | `yield` | ends the sort plan and returns the result; pandas sorts in one call | no pandas equivalent | `sort`, `sort plain`, `sort descending`, `sort ties`, `sort ties_descending`, `sort nulls_last`, `sort ascending`, `sort nulls_first`, `sort descending_nulls_first`, `sort two_keys`, `sort two_keys_descending`, `sort then`, `sort then_descending`, `sort head`, `sort tail`, `sort two_keys_head`, `sort text`, `sort text_descending` |
| Shelf labels | `align` | `s.align(other)` | not yet compared |  |
| Shelf labels | `diff` | `s.index.difference(other)` | not yet compared |  |
| Shelf labels | `distinct` | `s.index.unique()` | not yet compared |  |
| Shelf labels | `duplicated` | `s.index.duplicated()` | not yet compared |  |
| Shelf labels | `fillnull` | `s.index.fillna(v)` | not yet compared |  |
| Shelf labels | `find` | `s.index.get_loc(label)` | not yet compared |  |
| Shelf labels | `freq` | `s.index.value_counts()` | not yet compared |  |
| Shelf labels | `has` | `s.index.isin(labels)` | not yet compared |  |
| Shelf labels | `intersect` | `s.index.intersection(other)` | not yet compared |  |
| Shelf labels | `isnull` | `s.index.isna()` | not yet compared |  |
| Shelf labels | `map` | `s.index.map(fn)` | not yet compared |  |
| Shelf labels | `monotonic` | `s.index.is_monotonic_increasing` | not yet compared |  |
| Shelf labels | `notnull` | `s.index.notna()` | not yet compared |  |
| Shelf labels | `pos` | `s.index.get_indexer(labels)` | not yet compared |  |
| Shelf labels | `range` | the labels between two bounds; pandas selects with .loc[a:b] | no pandas equivalent |  |
| Shelf labels | `repeated` | `s.index.duplicated(keep=False)` | not yet compared |  |
| Shelf labels | `reset` | `s.reset_index(drop=True)` | not yet compared |  |
| Shelf labels | `set` | `s.set_axis(labels)` | not yet compared |  |
| Shelf labels | `slice` | `s.loc[a:b]` | not yet compared |  |
| Shelf labels | `sort` | `s.sort_index()` | not yet compared |  |
| Shelf labels | `symdiff` | `s.index.symmetric_difference(other)` | not yet compared |  |
| Shelf labels | `take` | `s.take(idx)` | not yet compared |  |
| Shelf labels | `unite` | `s.index.union(other)` | not yet compared |  |
| Shelf labels | `values` | `s.index.values` | not yet compared |  |
| DataFrame labels | `align` | `df.align(other)` | not yet compared |  |
| DataFrame labels | `codes` | `df.index.factorize()[0]` | not yet compared |  |
| DataFrame labels | `depth` | `df.index.nlevels` | not yet compared |  |
| DataFrame labels | `diff` | `df.index.difference(other)` | not yet compared |  |
| DataFrame labels | `distinct` | `df.index.unique()` | not yet compared |  |
| DataFrame labels | `drop` | `df.drop(labels)` | not yet compared |  |
| DataFrame labels | `duplicated` | `df.index.duplicated()` | not yet compared |  |
| DataFrame labels | `fillnull` | `df.index.fillna(v)` | not yet compared |  |
| DataFrame labels | `find` | `df.index.get_loc(label)` | not yet compared |  |
| DataFrame labels | `freq` | `df.index.value_counts()` | not yet compared |  |
| DataFrame labels | `has` | `df.index.isin(labels)` | not yet compared |  |
| DataFrame labels | `intersect` | `df.index.intersection(other)` | not yet compared |  |
| DataFrame labels | `isnull` | `df.index.isna()` | not yet compared |  |
| DataFrame labels | `levels` | `df.index.levels` | not yet compared |  |
| DataFrame labels | `map` | `df.index.map(fn)` | not yet compared |  |
| DataFrame labels | `monotonic` | `df.index.is_monotonic_increasing` | not yet compared |  |
| DataFrame labels | `names` | `df.index.names` | not yet compared |  |
| DataFrame labels | `notnull` | `df.index.notna()` | not yet compared |  |
| DataFrame labels | `order` | `df.index.argsort()` | not yet compared |  |
| DataFrame labels | `part` | `df.index.get_level_values(i)` | not yet compared |  |
| DataFrame labels | `pos` | `df.index.get_indexer(labels)` | not yet compared |  |
| DataFrame labels | `rename` | `df.rename(index=map)` | not yet compared |  |
| DataFrame labels | `repeated` | `df.index.duplicated(keep=False)` | not yet compared |  |
| DataFrame labels | `reset` | `df.reset_index(drop=True)` | not yet compared |  |
| DataFrame labels | `set` | `df.set_axis(labels)` | not yet compared |  |
| DataFrame labels | `slice` | `df.loc[a:b]` | not yet compared |  |
| DataFrame labels | `sort` | `df.sort_index()` | not yet compared |  |
| DataFrame labels | `swap` | `df.swaplevel()` | not yet compared |  |
| DataFrame labels | `symdiff` | `df.index.symmetric_difference(other)` | not yet compared |  |
| DataFrame labels | `take` | `df.take(idx)` | not yet compared |  |
| DataFrame labels | `unite` | `df.index.union(other)` | not yet compared |  |
| DataFrame labels | `values` | `df.index.values` | not yet compared |  |
| Shelf cast | `duration` | `pd.to_timedelta(o)` | not yet compared |  |
| Shelf cast | `note` | `s.astype(str)` | not yet compared |  |
| Shelf cast | `series` | `pd.to_numeric(o)` | not yet compared |  |
| Shelf cast | `timeline` | `pd.to_datetime(o)` | not yet compared |  |
| DataFrame cast | `duration` | `pd.to_timedelta(o)` | not yet compared |  |
| DataFrame cast | `note` | `df.astype(str)` | not yet compared |  |
| DataFrame cast | `series` | `pd.to_numeric(o)` | not yet compared |  |
| DataFrame cast | `timeline` | `pd.to_datetime(o)` | not yet compared |  |
| DataFrame contingency | `condition` | restricts the table to cells that meet a condition; pandas selects on the crosstab result | no pandas equivalent |  |
| DataFrame contingency | `dims` | `ct.index.names + ct.columns.names` | not yet compared |  |
| DataFrame contingency | `facet` | splits a table by one dimension into slices; pandas selects with .xs | no pandas equivalent |  |
| DataFrame contingency | `freq` | `pd.crosstab(a, b)` | not yet compared |  |
| DataFrame contingency | `marginalize` | `pd.crosstab(a, b, margins=True)` | not yet compared |  |
| DataFrame contingency | `ndim` | `ct.ndim` | not yet compared |  |
| DataFrame contingency | `shape` | `ct.shape` | not yet compared |  |
| DataFrame contingency | `share` | `pd.crosstab(a, b, normalize=True)` | not yet compared |  |
| DataFrame contingency | `slice` | `ct.loc[...]` | not yet compared |  |
| DataFrame contingency | `to_array` | `ct.to_numpy()` | not yet compared |  |
| DataFrame contingency | `to_frame` | `ct.reset_index()` | not yet compared |  |
| DataFrame column selection | `duration` | `df.select_dtypes("timedelta")` | not yet compared |  |
| DataFrame column selection | `like` | `df.filter(like=text)` | not yet compared |  |
| DataFrame column selection | `match` | `df.filter(regex=pattern)` | not yet compared |  |
| DataFrame column selection | `note` | `df.select_dtypes("object")` | not yet compared |  |
| DataFrame column selection | `prefix` | `df.filter(regex="^prefix")` | not yet compared |  |
| DataFrame column selection | `series` | `df.select_dtypes("number")` | not yet compared |  |
| DataFrame column selection | `suffix` | `df.filter(regex="suffix$")` | not yet compared |  |
| DataFrame column selection | `timeline` | `df.select_dtypes("datetime")` | not yet compared |  |
| DataFrame case selection | `at` | `df.at[label, col]` | not yet compared |  |
| DataFrame case selection | `labels` | `df.index` | not yet compared |  |
| DataFrame case selection | `pick` | `df.loc[labels]` | not yet compared |  |
| DataFrame case selection | `slice` | `df.iloc[a:b]` | not yet compared |  |
| DataFrame case selection | `span` | the first and last case label; pandas takes index[0] and index[-1] | no pandas equivalent |  |
| DataFrame case selection | `take` | `df.take(idx)` | not yet compared |  |
| DataFrame case selection | `where` | `df.where(mask)` | not yet compared |  |
| DataFrame SQL | `execute` | runs a SQL statement on the frame; pandas has no SQL of its own | no pandas equivalent |  |
| DataFrame SQL | `prepare` | prepares a SQL statement with parameters; pandas has no SQL of its own | no pandas equivalent |  |
| DataFrame prepared SQL | `execute` | runs a SQL statement on the frame; pandas has no SQL of its own | no pandas equivalent |  |
