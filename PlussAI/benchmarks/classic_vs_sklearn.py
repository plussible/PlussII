#!/usr/bin/env python3
"""pluss::ai::classic against scikit-learn: fit time, predict time and a quality score on identical data.

    classic_vs_sklearn.py <classic_bench executable> [--work DIR] [--only case,case] [--json out.json]

Run it with the cpp_env python. The script writes the datasets (fixed seeds) to DIR as raw float64 files, runs the C++
program on them, times scikit-learn on the same arrays, and scores both sets of outputs with the same code here.
Times are medians (milliseconds) of repeated fits and predicts after a warm-up; scikit-learn ensembles are timed with
n_jobs=-1 (all cores) and n_jobs=1.
"""
import json, os, platform, subprocess, sys, tempfile, time
import numpy as np
import sklearn
from sklearn import datasets, metrics
from sklearn.cluster import KMeans
from sklearn.decomposition import PCA
from sklearn.ensemble import (AdaBoostClassifier, BaggingClassifier, GradientBoostingClassifier, GradientBoostingRegressor,
                              HistGradientBoostingClassifier, HistGradientBoostingRegressor, RandomForestClassifier,
                              RandomForestRegressor)
from sklearn.linear_model import LinearRegression, LogisticRegression
from sklearn.naive_bayes import GaussianNB
from sklearn.neighbors import KNeighborsClassifier, KNeighborsRegressor
from sklearn.pipeline import make_pipeline
from sklearn.preprocessing import (MaxAbsScaler, MinMaxScaler, PolynomialFeatures, PowerTransformer, QuantileTransformer,
                                   RobustScaler, StandardScaler)
from sklearn.svm import SVC
from sklearn.tree import DecisionTreeClassifier, DecisionTreeRegressor

args = [a for a in sys.argv[1:] if not a.startswith("--")]
exe = args[0]


def opt(name, default=None):
    return sys.argv[sys.argv.index(name) + 1] if name in sys.argv else default


work = opt("--work") or tempfile.mkdtemp(prefix="classic_bench_")
only = opt("--only").split(",") if opt("--only") else None
os.makedirs(work, exist_ok=True)
out_dir = os.path.join(work, "out"); os.makedirs(out_dir, exist_ok=True)

# ---- data (seed 0 throughout) -------------------------------------------------------------------------------------
def save(name, **parts):
    for k, v in parts.items():
        np.ascontiguousarray(v, dtype=np.float64).tofile(os.path.join(work, f"{name}_{k}.f64"))


Xr, yr = datasets.make_regression(25000, 20, n_informative=10, noise=5.0, random_state=0)
Xc, yc = datasets.make_classification(25000, 20, n_informative=10, n_redundant=4, class_sep=1.0, random_state=0)
Xs, ys = datasets.make_classification(3000, 20, n_informative=10, n_redundant=4, class_sep=1.0, random_state=1)
Xb, yb = datasets.make_blobs(20000, 10, centers=8, cluster_std=2.0, random_state=0)
Xp = np.random.default_rng(0).standard_normal((50000, 12))
Xp[:, :4] = np.exp(Xp[:, :4])           # skewed columns for the quantile and power maps
Xp[:, 4:8] = Xp[:, 4:8] * 50 + 10       # wide columns for the scalers
D = {"reg": (Xr[:20000], yr[:20000], Xr[20000:], yr[20000:]), "clf": (Xc[:20000], yc[:20000], Xc[20000:], yc[20000:]),
     "small": (Xs[:2000], ys[:2000], Xs[2000:], ys[2000:]), "blobs": (Xb, yb, Xb[:1], yb[:1]),
     "prep": (Xp, Xp[:, 0], Xp[:1], Xp[:1, 0])}
for k, (a, b, c, d) in D.items():
    save(k, Xtr=a, ytr=b, Xte=c, yte=d)

# ---- scikit-learn side --------------------------------------------------------------------------------------------
def median(reps, fn):
    t = []
    for _ in range(reps):
        t0 = time.perf_counter(); fn(); t.append((time.perf_counter() - t0) * 1e3)
    t.sort()
    return t[len(t) // 2]


def r2(y, p): return metrics.r2_score(y, p)
def acc(y, p): return metrics.accuracy_score(y, np.rint(p))


def inertia(x, labels):
    return float(sum(((x[labels == k] - x[labels == k].mean(0)) ** 2).sum() for k in np.unique(labels)))


def evr(x, z):  # share of the total variance kept by the projected columns
    return float(z.var(0, ddof=1).sum() / x.var(0, ddof=1).sum())


def maxdiff(ref):
    return lambda out, ref=ref: float(np.abs(out - ref).max())


# case -> (data key, reps, [(label, estimator factory)], kind, score name, score fn(out, data))
def sup(key, reps, models, kind, name, fn):
    return (key, reps, models, kind, name, fn)


def jobs(cls, **kw):
    return [("sklearn n_jobs=-1", lambda: cls(n_jobs=-1, **kw)), ("sklearn n_jobs=1", lambda: cls(n_jobs=1, **kw))]


C = {
    "linear_reg": sup("reg", 7, [("sklearn", LinearRegression)], "sup", "test R2", r2),
    "logistic_clf": sup("clf", 5, [("sklearn", lambda: LogisticRegression(C=np.inf, max_iter=1000))], "sup", "test accuracy", acc),
    "tree_clf": sup("clf", 5, [("sklearn", lambda: DecisionTreeClassifier(random_state=0))], "sup", "test accuracy", acc),
    "tree_reg": sup("reg", 5, [("sklearn", lambda: DecisionTreeRegressor(random_state=0))], "sup", "test R2", r2),
    "forest_clf": sup("clf", 3, jobs(RandomForestClassifier, n_estimators=100, random_state=0), "sup", "test accuracy", acc),
    "forest_reg": sup("reg", 3, jobs(RandomForestRegressor, n_estimators=100, random_state=0), "sup", "test R2", r2),
    "boost_clf": sup("clf", 3, [("sklearn GradientBoosting", lambda: GradientBoostingClassifier(n_estimators=100, random_state=0)),
                                ("sklearn HistGradientBoosting", lambda: HistGradientBoostingClassifier(max_iter=100, random_state=0))],
                     "sup", "test accuracy", acc),
    "boost_reg": sup("reg", 3, [("sklearn GradientBoosting", lambda: GradientBoostingRegressor(n_estimators=100, random_state=0)),
                                ("sklearn HistGradientBoosting", lambda: HistGradientBoostingRegressor(max_iter=100, random_state=0))],
                     "sup", "test R2", r2),
    "adaboost_clf": sup("clf", 3, [("sklearn", lambda: AdaBoostClassifier(n_estimators=50, random_state=0))], "sup", "test accuracy", acc),
    "bagging_clf": sup("clf", 3, jobs(BaggingClassifier, n_estimators=50, random_state=0), "sup", "test accuracy", acc),
    "knn_clf": sup("clf", 5, [("sklearn", lambda: make_pipeline(StandardScaler(), KNeighborsClassifier(5)))], "sup", "test accuracy", acc),
    "knn_reg": sup("reg", 5, [("sklearn", lambda: make_pipeline(StandardScaler(), KNeighborsRegressor(5)))], "sup", "test R2", r2),
    "bayes_clf": sup("clf", 7, [("sklearn", GaussianNB)], "sup", "test accuracy", acc),
    "svm_clf": sup("small", 3, [("sklearn", lambda: SVC(kernel="rbf", C=1.0, gamma="scale"))], "sup", "test accuracy", acc),
}
UNSUP = {
    "kmeans": ("blobs", 5, [("sklearn", lambda: KMeans(8, n_init=4, max_iter=300, tol=1e-4, random_state=0))], "inertia (lower is better)"),
    "pca": ("clf", 5, [("sklearn", lambda: PCA(5))], "variance kept by 5 components"),
}
PREP = {
    "standard_scaler": (7, StandardScaler), "minmax_scaler": (7, MinMaxScaler), "robust_scaler": (7, RobustScaler),
    "maxabs_scaler": (7, MaxAbsScaler), "quantile_map": (5, lambda: QuantileTransformer(n_quantiles=1000, random_state=0)),
    "power_map": (3, lambda: PowerTransformer(method="yeo-johnson")), "polynomial_lift": (5, lambda: PolynomialFeatures(2, include_bias=False)),
}

names = [n for n in list(C) + list(UNSUP) + list(PREP) if only is None or n in only]
result = {}  # case -> {label: {fit, predict, score}}


def fit_predict(factory, reps, fit_fn, pred_fn):
    fit = median(reps, lambda: fit_fn(factory()))
    m = fit_fn(factory())
    return fit, median(reps, lambda: pred_fn(m)), m


for n in names:
    r = result.setdefault(n, {})
    if n in C:
        key, reps, models, _, sname, fn = C[n]
        xtr, ytr, xte, yte = D[key]
        for label, f in models:
            fit, pr, m = fit_predict(f, reps, lambda e: e.fit(xtr, ytr), lambda e: e.predict(xte))
            r[label] = dict(fit=fit, predict=pr, score=float(fn(yte, m.predict(xte))), sname=sname)
    elif n in UNSUP:
        key, reps, models, sname = UNSUP[n]
        x = D[key][0]
        for label, f in models:
            fit, pr, m = fit_predict(f, reps, lambda e: e.fit(x), lambda e: (e.predict(x) if n == "kmeans" else e.transform(x)))
            s = inertia(x, m.predict(x)) if n == "kmeans" else evr(x, m.transform(x))
            r[label] = dict(fit=fit, predict=pr, score=s, sname=sname)
    else:
        reps, f = PREP[n]
        x = D["prep"][0]
        fit = median(reps, lambda: f().fit_transform(x))
        m = f().fit(x)
        r["sklearn"] = dict(fit=fit, predict=median(reps, lambda: m.transform(x)), score=0.0, sname="max |diff| vs sklearn", ref=m.transform(x))

# ---- Series side --------------------------------------------------------------------------------------------------
cmd = [exe, work, out_dir] + names
lines = subprocess.run(cmd, capture_output=True, text=True, check=True).stdout.splitlines()
for line in lines:
    d = json.loads(line); n = d["case"]
    out = np.fromfile(os.path.join(out_dir, n + ".f64"))
    if n in C:
        _, _, _, _, sname, fn = C[n]; score = float(fn(D[C[n][0]][3], out))
    elif n == "kmeans":
        sname = UNSUP[n][3]; x = D["blobs"][0]
        lab = out.astype(int) if out.size == len(x) else out.reshape(len(x), -1).argmin(1)
        score = inertia(x, lab)
    elif n == "pca":
        sname = UNSUP[n][3]; x = D["clf"][0]; score = evr(x, out.reshape(len(x), -1))
    else:
        sname = "max |diff| vs sklearn"
        ref = result[n]["sklearn"]["ref"]
        score = float(np.abs(out.reshape(ref.shape) - ref).max()) if out.size == ref.size else float("nan")
    result[n]["pluss"] = dict(fit=d["fit_ms"], predict=d["predict_ms"], score=score, sname=sname)

import threadpoolctl
print(f"machine: {platform.platform()} {platform.processor()}; cores {os.cpu_count()}; sklearn {sklearn.__version__}, numpy {np.__version__}")
print("blas:", [(i['internal_api'], i['num_threads']) for i in threadpoolctl.threadpool_info()])
print("| case | library | fit ms | predict ms | quality | quality measure |\n|---|---|---:|---:|---:|---|")
for n, libs in result.items():
    for label, v in sorted(libs.items(), key=lambda kv: kv[0] != "pluss"):
        lab = "pluss classic" if label == "pluss" else label
        print(f"| {n} | {lab} | {v['fit']:.4g} | {v['predict']:.4g} | {v['score']:.5g} | {v['sname']} |")
if opt("--json"):
    json.dump({n: {l: {k: v for k, v in d.items() if k != 'ref'} for l, d in libs.items()} for n, libs in result.items()}, open(opt("--json"), "w"), indent=1)
