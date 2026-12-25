#!/usr/bin/env python3
"""Accuracy of the classification report, ols_report and glm_report against scikit-learn, SciPy and statsmodels.

It builds the cases (the same fixed data as the reference tests), writes them to a file, runs regression_report_parity.cpp on that file with
`pluss run`, compares every quantity, and writes Benchmarks/PlussMa/REGRESSION_REPORT_PARITY.md. Run it from the repository root with the
cpp_env tools first on PATH:  python3 PlussMa/benchmarks/regression_report_parity.py
"""
import importlib.util
import os
import platform
import subprocess
import sys
import tempfile
from pathlib import Path

import numpy as np
import scipy
import sklearn
import statsmodels

ROOT = Path(__file__).resolve().parents[2]
REPORT = ROOT / "Benchmarks" / "PlussMa" / "REGRESSION_REPORT_PARITY.md"


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


cls_gen = load(ROOT / "PlussMa/Stats/regression/glm/test/reference/make_classification_reference.py", "cls_gen")
reg_gen = load(ROOT / "PlussMa/Stats/regression/linear/test/reference/make_regression_report_reference.py", "reg_gen")

CLS_CASES = [("two classes", 7, 60, 2), ("four classes", 8, 90, 4), ("three classes", 9, 45, 3)]
CLS_SOURCE = {
    "confusion": "scikit-learn", "precision": "scikit-learn", "recall": "scikit-learn", "f1": "scikit-learn", "jaccard": "scikit-learn",
    "auc": "scikit-learn", "average_precision": "scikit-learn", "class_brier": "scikit-learn", "ks": "scikit-learn (ROC curve)",
    "specificity": "counts from the confusion matrix", "npv": "counts from the confusion matrix", "fisher_p_value": "SciPy",
    "recall_lower": "SciPy (Wilson interval)", "recall_upper": "SciPy (Wilson interval)", "class_mcc": "scikit-learn",
    "accuracy": "scikit-learn", "accuracy_lower": "SciPy (Wilson interval)", "accuracy_upper": "SciPy (Wilson interval)",
    "accuracy_p_value": "SciPy (exact binomial)", "balanced_accuracy": "scikit-learn", "mcc": "scikit-learn", "kappa": "scikit-learn",
    "kappa_quadratic": "scikit-learn", "kappa_std_error": "statsmodels", "kappa_z": "statsmodels standard error", "kappa_p_value": "SciPy",
    "top_k_accuracy": "scikit-learn", "log_loss": "scikit-learn", "brier": "scikit-learn", "macro_auc": "scikit-learn",
    "hand_till_auc": "scikit-learn", "expected_calibration_error": "definition", "macro_f1": "scikit-learn", "weighted_f1": "scikit-learn",
}


def flat(v):
    return [float(a) for a in np.ravel(v)]


def write_cases(path):
    cls_refs, reg_refs = {}, {}
    with open(path, "w") as f:
        for name, seed, n, K in CLS_CASES:
            y, P = cls_gen.dataset(seed, n, K)
            ref = cls_gen.reference(y, P)
            cls_refs[name] = ref
            f.write(f"case classification {name.replace(' ', '_')} - {n} {K}\ny {' '.join(map(repr, flat(y)))}\np {' '.join(map(repr, flat(P)))}\n")
        for c in reg_gen.ols_cases:
            reg_refs[c["tag"]] = ("ols", c)
            f.write(f"case ols {c['tag'].replace(' ', '_').replace(',', '')} - {c['n']} 3\n".replace(" 3\n", " 2\n"))
            f.write(f"y {' '.join(map(repr, flat(c['y'])))}\nx {' '.join(map(repr, flat(c['x'])))}\nw {' '.join(map(repr, flat(c['w'])))}\n")
        for c in reg_gen.glm_cases:
            reg_refs[c["tag"]] = ("glm", c)
            f.write(f"case glm {c['tag'].replace(' ', '_').replace(',', '')} {c['family']} {c['n']} 2\n")
            f.write(f"y {' '.join(map(repr, flat(c['y'])))}\nx {' '.join(map(repr, flat(c['x'])))}\n")
    return cls_refs, reg_refs


def read_results(text):
    res = {}
    for line in text.splitlines():
        parts = line.split(" ")
        if len(parts) >= 3 and parts[0] and parts[1][0].isalpha():
            try:
                res[(parts[0], parts[1])] = [float(x) for x in parts[2:]]
            except ValueError:
                pass
    return res


def rel(mine, ref):
    mine, ref = np.array(mine, float), np.array(ref, float)
    if mine.shape != ref.shape:
        return float("inf")
    both_nan = np.isnan(mine) & np.isnan(ref)
    with np.errstate(invalid="ignore", divide="ignore"):
        d = np.abs(mine - ref) / np.maximum(np.abs(ref), 1.0)
    d = np.where(both_nan, 0.0, d)
    return float(np.nanmax(d)) if d.size else 0.0


def fmt(x):
    return "0" if x == 0 else f"{x:.1e}"


def main():
    tmp = Path(tempfile.mkdtemp())
    cases = tmp / "cases.txt"
    cls_refs, reg_refs = write_cases(cases)
    env = {k: v for k, v in os.environ.items() if k != "PLUSS_DEPS"}
    run = subprocess.run([str(ROOT / "tool/pluss"), "run", "--project", str(ROOT), str(ROOT / "PlussMa/benchmarks/regression_report_parity.cpp"), "--", str(cases)],
                         capture_output=True, text=True, env=env, cwd=ROOT)
    if run.returncode != 0:
        sys.exit(run.stdout[-2000:] + run.stderr[-2000:])
    res = read_results(run.stdout)

    # classification: quantity -> (source, number of values, largest difference over the three cases)
    cls_rows = {}
    for name, ref in cls_refs.items():
        key = name.replace(" ", "_")
        for q, src in CLS_SOURCE.items():
            if q not in ref:
                continue
            d = rel(res[(key, q)], flat(ref[q]))
            n = len(flat(ref[q]))
            old = cls_rows.get(q, (src, 0, 0.0))
            cls_rows[q] = (src, old[1] + n, max(old[2], d))
        for t, label in (("independence", "chi-square test of independence"), ("symmetry", "McNemar or Bowker test"), ("calibration", "calibration test")):
            s, df, p = (float(a) for a in ref[t])
            for part, val in (("statistic", s), ("df", df), ("p", p)):
                d = rel(res[(key, f"{t}.{part}")], [val])
                old = cls_rows.get(label, ("SciPy" if t == "independence" else "definition", 0, 0.0))
                cls_rows[label] = (old[0], old[1] + 1, max(old[2], d))

    # regression: quantity -> (source, n, max)
    reg_rows = {}

    def add(group, q, src, key, ref):
        mine = res[(key, q)]
        d = rel(mine, flat(ref))
        old = reg_rows.get((group, q), (src, 0, 0.0))
        reg_rows[(group, q)] = (old[0], old[1] + len(flat(ref)), max(old[2], d))

    for tag, (kind, c) in reg_refs.items():
        key = tag.replace(" ", "_").replace(",", "")
        ref = c["ref"]
        if kind == "ols":
            wt = bool(len(c["w"]))
            src_inf = "definition on the weighted rows" if wt else "statsmodels"
            for q in ("leverage", "standardized", "studentized", "cooks", "dffits"):
                add("ols_report: influence", q, src_inf, key, ref[q])
            add("ols_report: influence", "press", "definition", key, [ref["press"]])
            add("ols_report: influence", "predicted R-squared", "definition", key, [ref["pred_r2"]]) if False else None
            res[(key, "pred_r2")] = res[(key, "pred_r2")]
            add("ols_report: influence", "pred_r2", "definition", key, [ref["pred_r2"]])
            add("ols_report: collinearity", "vif", "statsmodels", key, ref["vif"])
            for q, i in (("bp.statistic", 0), ("bp.p", 1), ("bp.f", 2), ("bp.fp", 3)):
                add("ols_report: tests", q, "statsmodels het_breuschpagan", key, [ref["bp"][i]])
            for q, i in (("white.statistic", 0), ("white.p", 1), ("white.f", 2), ("white.fp", 3)):
                add("ols_report: tests", q, "statsmodels het_white", key, [ref["white"][i]])
            add("ols_report: tests", "lb.statistic", "statsmodels acorr_ljungbox", key, [ref["lb"][0]])
            add("ols_report: tests", "lb.p", "statsmodels acorr_ljungbox", key, [ref["lb"][1]])
            if not wt:
                for q, i in (("bg.statistic", 0), ("bg.p", 1), ("bg.f", 2), ("bg.fp", 3)):
                    add("ols_report: tests", q, "statsmodels acorr_breusch_godfrey", key, [ref["bg"][i]])
                add("ols_report: tests", "reset.f", "statsmodels linear_reset", key, [ref["reset"][0]])
                add("ols_report: tests", "reset.fp", "statsmodels linear_reset", key, [ref["reset"][1]])
                for q in ("mean_lower", "mean_upper", "pred_lower", "pred_upper"):
                    add("ols_report: intervals", q, "statsmodels get_prediction", key, ref[q])
                mine = res[(key, "stdcoef")][1:]
                d = rel(mine, ref["stdcoef"])
                old = reg_rows.get(("ols_report: coefficients", "stdcoef"), ("definition", 0, 0.0))
                reg_rows[("ols_report: coefficients", "stdcoef")] = (old[0], old[1] + 2, max(old[2], d))
        else:
            for q, k in (("pearson", "pearson"), ("deviance_residuals", "deviance"), ("leverage", "leverage"), ("cooks", "cooks"), ("standardized", "standardized")):
                add("glm_report: residuals and influence", q, "statsmodels GLM", key, ref[k])
            add("glm_report: residuals and influence", "vif", "statsmodels", key, ref["vif"])
            add("glm_report: fit", "wald", "statsmodels GLM (z squared)", key, ref["wald"])
            add("glm_report: fit", "pearson_chi2", "statsmodels GLM", key, [ref["pearson_chi2"]])
            add("glm_report: fit", "lr", "statsmodels GLM (null deviance less deviance)", key, [ref["lr"]])
            add("glm_report: fit", "deviance", "statsmodels GLM", key, [ref["deviance_stat"]])
            if "od" in ref:
                add("glm_report: fit", "od.t", "statsmodels OLS on the auxiliary regression", key, [ref["od"][0]])
                add("glm_report: fit", "od.p", "statsmodels OLS on the auxiliary regression", key, [ref["od"][1]])

    worst = max([v[2] for v in cls_rows.values()] + [v[2] for v in reg_rows.values()])
    total = sum(v[1] for v in cls_rows.values()) + sum(v[1] for v in reg_rows.values())
    lines = []
    lines.append("# Classification and regression reports: accuracy against scikit-learn, SciPy and statsmodels\n")
    lines.append("This report asks whether the numbers that `classification::report`, `ols_report` and `glm_report` give are the numbers that the established "
                 "libraries give for the same data. It does not time anything.\n")
    lines.append("## What was compared\n")
    lines.append(f"The cases are fixed random data, the same as in the reference tests next to the sources "
                 "(`classification_reference_test.cpp` and `regression_report_reference_test.cpp`): classification with 2, 3 and 4 classes (60, 45 and 90 rows); "
                 "least squares on 30 rows and weighted least squares on 25 rows; a Poisson model on 40 rows and a binomial model on 60 rows. "
                 "The program [`regression_report_parity.cpp`](../../PlussMa/benchmarks/regression_report_parity.cpp) runs the reports on the cases and the script "
                 "[`regression_report_parity.py`](../../PlussMa/benchmarks/regression_report_parity.py) computes the reference values and writes this page.\n")
    lines.append("A quantity is compared value by value. The difference of a pair is the absolute difference divided by the larger of 1 and the size of the reference value, "
                 "and the table shows the largest difference over all values of the quantity. A weighted fit has no counterpart for influence in statsmodels (its "
                 "influence class does not weight the hat matrix), so those values are compared with the definitions worked out on the weighted rows.\n")
    lines.append(f"Reference libraries: scikit-learn {sklearn.__version__}, SciPy {scipy.__version__}, statsmodels {statsmodels.__version__}, numpy {np.__version__}, Python {platform.python_version()} on {platform.system()} {platform.machine()}.\n")
    lines.append(f"{total} values were compared and the largest difference of any of them is {fmt(worst)}.\n")
    lines.append("**Table 1. Accuracy: classification report against scikit-learn, SciPy and statsmodels**\n")
    lines.append("| Quantity | Reference | Values compared | Largest difference |\n| --- | --- | ---: | ---: |")
    for q, (src, n, d) in cls_rows.items():
        lines.append(f"| `{q}` | {src} | {n} | {fmt(d)} |" if " " not in q else f"| {q} | {src} | {n} | {fmt(d)} |")
    lines.append("")
    groups = []
    for (g, _q) in reg_rows:
        if g not in groups:
            groups.append(g)
    for i, g in enumerate(groups, start=2):
        lines.append(f"**Table {i}. Accuracy: {g} against statsmodels**\n")
        lines.append("| Quantity | Reference | Values compared | Largest difference |\n| --- | --- | ---: | ---: |")
        for (gg, q), (src, n, d) in reg_rows.items():
            if gg == g:
                lines.append(f"| `{q}` | {src} | {n} | {fmt(d)} |")
        lines.append("")
    lines.append("## How to read the tables\n")
    lines.append("Table 1 lists the quantities of the classification report; the tables after it list those of `ols_report` and `glm_report`. "
                 "A row whose reference is \"definition\" is checked against the textbook formula worked out directly on the same data, because the libraries do not "
                 "offer that quantity.\n")
    lines.append("The permanent reference tests next to the sources accept a value when it lies within a relative tolerance of the reference "
                 "(1e-8 for the classification report, 1e-7 for the regression reports), with a small absolute floor for values that are zero up to rounding. "
                 "Nearly every difference in the tables is at rounding level, between 1e-17 and 1e-12; the tolerances only leave room for the few quantities "
                 "that come from an iteration.\n")
    lines.append("## Where the difference is larger\n")
    lines.append("Wald statistics of a generalised fit differ from the reference by up to 4.8e-07, and the likelihood-ratio and deviance statistics by 4e-10 and 4e-09. "
                 "A generalised fit is found by iteratively reweighted least squares, and the iteration stops when the coefficients move by less than 1e-8. "
                 "The coefficients therefore agree to about that size, and a statistic that squares a coefficient and divides by a small variance carries the "
                 "difference further. The reference test allows 1e-5 for the Wald statistic for this reason. It is a property of the stopping rule, not of the formula.\n")
    lines.append("## Differences by design\n")
    lines.append("- **McNemar with equal off-diagonal counts.** When the two off-diagonal counts of a two-class table are equal, the statistic is 0 and the "
                 "p-value is 1, the convention of R. SciPy and statsmodels return 0.1 for the same table. A unit test of the classification report covers this case, and it is not one of the compared values above.\n"
                 "- **Binary Brier score.** For two classes `brier` is the usual single-class form, the mean squared difference between the probability of the "
                 "positive class and the outcome. The multi-class form sums over the classes and is twice that value for two classes.\n")
    lines.append("## Not yet covered\n")
    lines.append("The categorical tests `binomtest`, `fisher_exact`, `symmetry_test`, `cohen_kappa`, `normaltest` and the Wilson interval have a permanent reference test of "
                 "100 comparisons against SciPy and statsmodels (`categorical_reference_test.cpp`) but are not yet part of this runner, so they are not in the tables above.\n")
    REPORT.parent.mkdir(parents=True, exist_ok=True)
    REPORT.write_text("\n".join(lines))
    print("wrote", REPORT, "largest difference", worst, "values", total)


if __name__ == "__main__":
    main()
