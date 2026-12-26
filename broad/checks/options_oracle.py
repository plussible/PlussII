import os
import pandas as pd, numpy as np
d = pd.read_csv(os.path.join(os.environ["BROAD_DATA"], "options.csv"))
print("quotes", len(d), "days", d.Date.nunique(), "first", d.Date.min(), "last", d.Date.max())
f = d[d.Date == d.Date.min()]
c, p = f[f.isCall == 1], f[f.isCall == 0]
print("day1 calls", len(c), "puts", len(p), "mean call iv", c.ImpliedVol.mean(), "mean put iv", p.ImpliedVol.mean())
g = d.groupby("Date")
skew = g.apply(lambda x: x[x.isCall == 0].ImpliedVol.mean() - x[x.isCall == 1].ImpliedVol.mean())
more = g.apply(lambda x: (x.isCall == 0).sum() > (x.isCall == 1).sum()).sum()
print("days more puts", more, "mean skew", skew.mean(), "nan skew days", skew.isna().sum())
