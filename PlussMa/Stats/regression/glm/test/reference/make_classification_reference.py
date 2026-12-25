#!/usr/bin/env python3
"""Writes ../classification_reference_test.cpp: fixed data and the values that scikit-learn, SciPy and statsmodels give for it.

The test it writes has no dependency on those packages; they are needed only to run this script again. Rerun it only when the reference
data should change:  python3 make_classification_reference.py
"""
import itertools
from pathlib import Path

import numpy as np
import statsmodels.api as sm
from scipy import stats
from sklearn import metrics as m
from statsmodels.stats.inter_rater import cohens_kappa

OUT = Path(__file__).resolve().parent.parent / "classification_reference_test.cpp"


def lit(values):
    return "{" + ", ".join(repr(float(v)) if np.isfinite(v) else ("INFINITY" if v > 0 else "NAN") for v in np.ravel(values)) + "}"


def dataset(seed, n, K):
    rng = np.random.default_rng(seed)
    y = rng.integers(0, K, n)
    z = rng.normal(size=(n, K)) + 1.6 * np.eye(K)[y] * rng.uniform(0.3, 1, size=(n, 1))
    p = np.exp(z)
    p /= p.sum(1, keepdims=True)
    return y, p


def reference(y, P):
    N, K = P.shape
    pred = P.argmax(1)
    cm = m.confusion_matrix(y, pred, labels=range(K))
    Y = np.eye(K)[y]
    ref = {}
    ref["confusion"] = cm
    ref["precision"] = m.precision_score(y, pred, average=None)
    ref["recall"] = m.recall_score(y, pred, average=None)
    ref["f1"] = m.f1_score(y, pred, average=None)
    ref["jaccard"] = m.jaccard_score(y, pred, average=None)
    ref["auc"] = [m.roc_auc_score(Y[:, k], P[:, k]) for k in range(K)]
    ref["average_precision"] = [m.average_precision_score(Y[:, k], P[:, k]) for k in range(K)]
    ref["class_brier"] = [m.brier_score_loss(Y[:, k], P[:, k]) for k in range(K)]
    ref["ks"] = [(lambda f: (f[1] - f[0]).max())(m.roc_curve(Y[:, k], P[:, k])) for k in range(K)]
    spec, npv, fisher, lo, hi, cmcc = [], [], [], [], [], []
    for k in range(K):
        tp = cm[k, k]; fn = cm[k].sum() - tp; fp = cm[:, k].sum() - tp; tn = cm.sum() - tp - fn - fp
        spec.append(tn / (tn + fp)); npv.append(tn / (tn + fn))
        fisher.append(stats.fisher_exact([[tp, fn], [fp, tn]], alternative="greater").pvalue)
        ci = stats.binomtest(int(tp), int(tp + fn)).proportion_ci(0.95, method="wilson"); lo.append(ci.low); hi.append(ci.high)
        cmcc.append(m.matthews_corrcoef(Y[:, k], (pred == k).astype(int)))
    ref.update(specificity=spec, npv=npv, fisher_p_value=fisher, recall_lower=lo, recall_upper=hi, class_mcc=cmcc)
    ref["accuracy"] = m.accuracy_score(y, pred)
    ci = stats.binomtest(int((pred == y).sum()), N).proportion_ci(0.95, method="wilson")
    ref["accuracy_lower"], ref["accuracy_upper"] = ci.low, ci.high
    ref["accuracy_p_value"] = stats.binomtest(int((pred == y).sum()), N, np.bincount(y).max() / N, alternative="greater").pvalue
    ref["balanced_accuracy"] = m.balanced_accuracy_score(y, pred)
    ref["mcc"] = m.matthews_corrcoef(y, pred)
    ref["kappa"] = m.cohen_kappa_score(y, pred)
    ref["kappa_quadratic"] = m.cohen_kappa_score(y, pred, weights="quadratic")
    ref["kappa_std_error"] = cohens_kappa(cm).std_kappa
    r = cm.sum(1) / N; c = cm.sum(0) / N; pe = (r * c).sum()
    z = ref["kappa"] / (np.sqrt(pe + pe ** 2 - (r * c * (r + c)).sum()) / ((1 - pe) * np.sqrt(N)))
    ref["kappa_z"], ref["kappa_p_value"] = z, 2 * stats.norm.sf(abs(z))
    ref["top_k_accuracy"] = m.top_k_accuracy_score(y, P, k=2, labels=range(K)) if K > 2 else 1.0
    ref["log_loss"] = m.log_loss(y, P, labels=range(K))
    ref["brier"] = m.brier_score_loss(y, P[:, 1]) if K == 2 else float(np.mean(((P - Y) ** 2).sum(1)))
    ref["macro_auc"] = float(np.mean(ref["auc"]))
    ref["hand_till_auc"] = m.roc_auc_score(y, P, multi_class="ovo", average="macro") if K > 2 else ref["macro_auc"]
    ref["macro_f1"] = m.f1_score(y, pred, average="macro")
    ref["weighted_f1"] = m.f1_score(y, pred, average="weighted")
    chi = stats.chi2_contingency(cm, correction=False)
    ref["independence"] = [chi.statistic, chi.dof, chi.pvalue]
    if K == 2:
        b, cc = cm[0, 1], cm[1, 0]
        st = (abs(b - cc) - 1) ** 2 / (b + cc) if b != cc else 0.0
        ref["symmetry"] = [st, 1, stats.chi2.sf(st, 1)]
    else:
        st = df = 0
        for a, b in itertools.combinations(range(K), 2):
            if cm[a, b] + cm[b, a] > 0:
                st += (cm[a, b] - cm[b, a]) ** 2 / (cm[a, b] + cm[b, a]); df += 1
        ref["symmetry"] = [st, df, stats.chi2.sf(st, df)]
    conf = P.max(1); hit = pred == y; bins = np.minimum((conf * 10).astype(int), 9)
    ref["expected_calibration_error"] = sum(abs(hit[bins == b].mean() - conf[bins == b].mean()) * (bins == b).sum() / N for b in range(10) if (bins == b).any())
    st = used = 0
    for b in range(10):
        s = bins == b
        if s.any() and 0 < conf[s].mean() < 1:
            cf = conf[s].mean(); st += s.sum() * (hit[s].mean() - cf) ** 2 / (cf * (1 - cf)); used += 1
    ref["calibration"] = [st, used - 2, stats.chi2.sf(st, used - 2)]
    return ref


SCALARS = ["accuracy", "accuracy_lower", "accuracy_upper", "accuracy_p_value", "balanced_accuracy", "mcc", "kappa", "kappa_quadratic", "kappa_std_error",
           "kappa_z", "kappa_p_value", "top_k_accuracy", "log_loss", "brier", "macro_auc", "hand_till_auc", "expected_calibration_error"]
VECTORS = ["precision", "recall", "f1", "jaccard", "auc", "average_precision", "class_brier", "ks", "specificity", "npv", "fisher_p_value", "recall_lower",
           "recall_upper", "class_mcc"]
TESTS = ["independence", "symmetry", "calibration"]


def emit_case(name, y, P):
    ref = reference(y, P)
    N, K = P.shape
    s = f"  {{\n    const std::vector<double> y = {lit(y)};\n    const std::vector<double> p = {lit(P)};\n"
    s += f"    const auto r = cls::report(vec(y), mat(p, {N}, {K}));\n    const std::string label = \"{name}\";\n"
    s += f"    expect_vec(label + \" confusion\", items(r.confusion), {lit(ref['confusion'])});\n"
    for f in VECTORS:
        s += f"    expect_vec(label + \" {f}\", items(r.{f}), {lit(ref[f])});\n"
    for f in SCALARS:
        s += f"    expect_num(label + \" {f}\", r.{f}, {lit(ref[f])[1:-1]});\n"
    for t in TESTS:
        a, b, c = ref[t]
        s += f"    expect_num(label + \" {t} statistic\", r.{t}.statistic, {float(a)!r});\n    expect_num(label + \" {t} df\", r.{t}.df, {float(b)!r});\n    expect_num(label + \" {t} p\", r.{t}.p_value, {float(c)!r});\n"
    s += f"    expect_num(label + \" macro f1\", r.macro.f1, {float(ref['macro_f1'])!r});\n    expect_num(label + \" weighted f1\", r.weighted.f1, {float(ref['weighted_f1'])!r});\n  }}\n"
    return s


def emit_multinomial():
    rng = np.random.default_rng(11)
    n, K = 150, 3
    X = rng.normal(size=(n, 2))
    B = np.array([[0, 0], [1.0, -0.5], [-0.8, 0.9]])
    a = np.array([0.0, 0.3, -0.2])
    eta = a + X @ B.T
    pr = np.exp(eta); pr /= pr.sum(1, keepdims=True)
    y = np.array([rng.choice(K, p=row) for row in pr])
    res = sm.MNLogit(y, sm.add_constant(X)).fit(disp=0, maxiter=200, tol=1e-12)
    # statsmodels params: [terms, K-1]; the library stores [K-1, terms]
    coef = np.asarray(res.params).T; se = np.asarray(res.bse).T; zv = np.asarray(res.tvalues).T; pv = np.asarray(res.pvalues).T
    lo, hi = (np.asarray(res.conf_int())[k].T if False else None for k in range(2)) if False else (None, None)
    ci = np.asarray(res.conf_int())          # [K-1, terms, 2]
    lo = ci[:, :, 0]; hi = ci[:, :, 1]
    s = f"  {{\n    const std::vector<double> y = {lit(y)};\n    const std::vector<double> x = {lit(X)};\n"
    s += f"    const auto fit = cls::multinomial_fit(vec(y), mat(x, {n}, 2));\n"
    for f, v in [("coefficients", coef), ("std_errors", se), ("z_values", zv), ("p_values", pv), ("conf_lower", lo), ("conf_upper", hi)]:
        s += f"    expect_vec(\"multinomial {f}\", items(fit.{f}), {lit(v)}, 1e-6);\n"
    for f, v in [("log_likelihood", res.llf), ("null_log_likelihood", res.llnull), ("pseudo_rsquared", res.prsquared), ("lr_statistic", res.llr),
                 ("lr_df", res.df_model), ("lr_p_value", res.llr_pvalue), ("aic", res.aic), ("bic", res.bic)]:
        s += f"    expect_num(\"multinomial {f}\", fit.{f}, {float(v)!r}, 1e-6);\n"
    s += "  }\n"
    return s


HEADER = '''// Generated by reference/make_classification_reference.py: do not edit by hand.
//
// The classification report and the multinomial fit against values that scikit-learn, SciPy and statsmodels give for the same fixed data
// (random draws, kept in this file): the confusion matrix, every per-class rate and score, the intervals, and each hypothesis test with its
// statistic, degrees of freedom and p-value. A value that moves by more than the tolerance means a calculation has changed.
#include <pluss/ma.h>

#include <cmath>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using pluss::ScalarType;
using pluss::Series;
namespace cls = pluss::subsp::stats::classification;

const auto cfg = pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);
Series vec(const std::vector<double>& d) { return pluss::make_series(d, {static_cast<std::int64_t>(d.size())}, cfg); }
Series mat(const std::vector<double>& d, std::int64_t r, std::int64_t c) { return pluss::make_series(d, {r, c}, cfg); }
std::vector<double> items(const Series& s) { return s.to(ScalarType::Float64).reshape({-1}).items<double>(); }

int failures = 0;
void report_failure(const std::string& what, const std::string& detail) {
  ++failures;
  std::cerr << "MISMATCH " << what << ": " << detail << "\\n";
}
bool same(double a, double b, double tol) {
  if (std::isnan(a) || std::isnan(b)) return std::isnan(a) && std::isnan(b);
  if (std::isinf(a) || std::isinf(b)) return a == b;
  return std::abs(a - b) <= tol * std::abs(b) + 1e-14;   // relative, with a floor for values that are zero up to rounding
}
void expect_num(const std::string& what, double mine, double ref, double tol = 1e-8) {
  if (!same(mine, ref, tol)) report_failure(what, std::to_string(mine) + " against " + std::to_string(ref));
}
void expect_vec(const std::string& what, const std::vector<double>& mine, const std::vector<double>& ref, double tol = 1e-8) {
  if (mine.size() != ref.size()) { report_failure(what, "different lengths"); return; }
  for (std::size_t i = 0; i < ref.size(); ++i) expect_num(what + "[" + std::to_string(i) + "]", mine[i], ref[i], tol);
}

}  // namespace

int main() {
  try {
'''
FOOTER = '''    if (failures != 0) { std::cerr << failures << " values differ from the reference\\n"; return 1; }
    std::cout << "classification reference checks passed\\n";
    return 0;
  } catch (const std::exception& e) {
    std::cerr << "classification reference test failed: " << e.what() << "\\n";
    return 1;
  }
}
'''
if __name__ == "__main__":
    body = ""
    for name, seed, n, K in [("two classes", 7, 60, 2), ("four classes", 8, 90, 4), ("three classes", 9, 45, 3)]:
        y, P = dataset(seed, n, K)
        body += emit_case(name, y, P)
    body += emit_multinomial()
    OUT.write_text(HEADER + body + FOOTER)
    print("wrote", OUT)
