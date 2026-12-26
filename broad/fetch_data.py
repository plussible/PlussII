"""Builds the data folder the projects read (data/market) from public files, so that no data of anyone's is stored here.

    python fetch_data.py <folder>
housing.csv comes from a public GitHub repository as it is. exreturns.csv and RV5.csv are made from a public daily price series
(the S&P 500 index and the VIX, from FRED): the log returns, and the mean of the last five squared returns. options.csv is a
generated option file with the columns the projects read: one chain per day on 1,000 of those dates, with the index level of that
day and the day's VIX as the at-the-money volatility, a different number of calls and puts each day (some days have no puts),
prices from the Black-Scholes formula on a volatility smile."""
import csv
import io
import math
import os
import sys
import urllib.request

import numpy as np

HOUSING = "https://raw.githubusercontent.com/ageron/handson-ml/master/datasets/housing/housing.csv"
SP500 = "https://fred.stlouisfed.org/graph/fredgraph.csv?id=SP500"
VIX = "https://fred.stlouisfed.org/graph/fredgraph.csv?id=VIXCLS"


def get(url):
    for attempt in range(4):
        try:
            with urllib.request.urlopen(url, timeout=60) as r:
                return r.read().decode("utf-8")
        except Exception:
            if attempt == 3:
                raise


def phi(x):
    return 0.5 * (1.0 + math.erf(x / math.sqrt(2.0)))


def bs(spot, strike, t, r, vol, call):
    d1 = (math.log(spot / strike) + (r + 0.5 * vol * vol) * t) / (vol * math.sqrt(t))
    d2 = d1 - vol * math.sqrt(t)
    if call:
        return spot * phi(d1) - strike * math.exp(-r * t) * phi(d2), math.exp(-0.5 * d1 * d1) / math.sqrt(2 * math.pi) * spot * math.sqrt(t)
    return strike * math.exp(-r * t) * phi(-d2) - spot * phi(-d1), math.exp(-0.5 * d1 * d1) / math.sqrt(2 * math.pi) * spot * math.sqrt(t)


def main(out):
    os.makedirs(out, exist_ok=True)
    text = get(HOUSING)
    open(os.path.join(out, "housing.csv"), "w", newline="").write(text)
    def series(url):
        found = {}
        for d, v in list(csv.reader(io.StringIO(get(url))))[1:]:
            try:
                found[int(d.replace("-", ""))] = float(v)
            except ValueError:
                pass
        return found

    level, vix = series(SP500), series(VIX)
    both = sorted(d for d in level if d in vix and level[d] > 0)
    price = np.array([level[d] for d in both])
    vol_level = np.array([vix[d] for d in both]) / 100.0
    dates = both
    ret = np.diff(np.log(price))
    day = np.array(dates[1:])
    rv = np.array([np.mean(ret[max(0, i - 4):i + 1] ** 2) for i in range(len(ret))])
    with open(os.path.join(out, "exreturns.csv"), "w") as f:
        f.write("exret,Date\n")
        for e, d in zip(ret, day):
            f.write("%r,%d\n" % (float(e), d))
    with open(os.path.join(out, "RV5.csv"), "w") as f:
        f.write("Date,rv5\n")
        for d, v in zip(day, rv):
            f.write("%d,%r\n" % (d, float(v)))
    rng = np.random.default_rng(20261226)
    pick = np.linspace(0, len(day) - 1, min(1000, len(day))).astype(int)
    head = ("Date,DTM,YTM,RiskFree,StockPrice,ForwardPrice,ExDivPrice,Dividends,bDTM,OptionID,isCall,Strike,Moneyness,OptionAsk,OptionBid,"
            "OptionPrice,Volume,OpenInterest,ImpliedVolOM,isWeekly,ImpliedVol,RD,Vega\n")
    ident, count = 11000000, 0
    with open(os.path.join(out, "options.csv"), "w") as f:
        f.write(head)
        for i in pick:
            spot = float(price[i + 1])
            base = float(vol_level[i + 1])
            calls, puts = int(rng.integers(6, 70)), int(rng.integers(0, 60)) if rng.random() > 0.08 else 0
            for is_call, n in ((1, calls), (0, puts)):
                for _ in range(n):
                    dtm = int(rng.choice([7, 14, 30, 38, 60, 91, 182]))
                    t, r = dtm / 365.0, 0.03 + 0.02 * float(rng.random())
                    k = float(np.round(spot * (0.8 + 0.4 * rng.random()) / 5.0) * 5.0)
                    vol = base + 0.5 * (k / spot - 1.0) ** 2 + 0.01 * float(rng.standard_normal())
                    vol = max(vol, 0.05)
                    price_, vega = bs(spot, k, t, r, vol, is_call)
                    price_ = max(price_, 0.05)
                    ident += 1
                    count += 1
                    f.write("%d,%d,%r,%r,%r,%r,%r,%r,%d,%d,%d,%r,%r,%r,%r,%r,%d,%d,%r,%d,%r,%r,%r\n" % (
                        day[i], dtm, t, r, spot, spot * math.exp(r * t), spot, 0.02, int(dtm * 0.7), ident, is_call, k, k / spot,
                        price_ + 0.25, max(price_ - 0.25, 0.0), price_, int(rng.integers(0, 5000)), int(rng.integers(0, 4000)),
                        vol + 0.002, int(dtm <= 14), vol, 0.0001, vega))
    print("housing %d rows, returns %d days, options %d rows over %d days" % (text.count("\n") - 1, len(day), count, len(pick)))


if __name__ == "__main__":
    main(sys.argv[1])
