#!/usr/bin/env python3
"""Writes ../regression_report_reference_test.cpp: fixed data and the values that statsmodels gives for it.

The test it writes has no dependency on statsmodels; it is needed only to run this script again:  python3 make_regression_report_reference.py
"""
from pathlib import Path

import numpy as np
import statsmodels.api as sm
import statsmodels.stats.diagnostic as dx
from statsmodels.stats.outliers_influence import OLSInfluence, variance_inflation_factor
from statsmodels.stats.diagnostic import acorr_ljungbox

OUT = Path(__file__).resolve().parent.parent / "regression_report_reference_test.cpp"


def lit(v):
    return "{" + ", ".join(repr(float(a)) if np.isfinite(a) else "NAN" for a in np.ravel(v)) + "}"


lines = []
def put(kind, name, value):
    lines.append(f'    expect_{kind}("{name}", {lit(value) if kind == "vec" else repr(float(value))}, {{}});')


def case_ols(tag, seed, n, weights):
    rng = np.random.default_rng(seed)
    x = rng.normal(size=(n, 2)); x[:, 1] += 0.4 * x[:, 0]
    y = 1 + x @ [1.0, -0.5] + rng.normal(size=n) * (1 + 0.5 * np.abs(x[:, 0]))
    w = rng.uniform(0.5, 2.0, n) if weights else None
    X = sm.add_constant(x)
    r = (sm.WLS(y, X, weights=w) if weights else sm.OLS(y, X)).fit()
    if weights:
        e = r.resid * np.sqrt(w); Xw = X * np.sqrt(w)[:, None]; yw = y * np.sqrt(w)
    else:
        e, Xw, yw = r.resid, X, y
    inf = OLSInfluence(r)
    out = {"y": y, "x": x.ravel(), "w": w if weights else [], "tag": tag, "n": n}
    ref = {}
    if weights:
        # statsmodels' influence class does not weight the hat matrix of a weighted fit, so these come from the definitions on the scaled rows
        H = np.einsum("ij,jk,ik->i", Xw, np.linalg.inv(Xw.T @ Xw), Xw)
        k = X.shape[1]; mse = float(e @ e) / (n - k)
        s2 = (float(e @ e) - e**2 / (1 - H)) / (n - k - 1)
        ref["leverage"] = H
        ref["standardized"] = e / np.sqrt(mse * (1 - H))
        ref["studentized"] = e / np.sqrt(s2 * (1 - H))
        ref["cooks"] = e**2 * H / (k * mse * (1 - H) ** 2)
        ref["dffits"] = ref["studentized"] * np.sqrt(H / (1 - H))
        hat = H
    else:
        ref["leverage"] = inf.hat_matrix_diag
        ref["standardized"] = inf.resid_studentized_internal
        ref["studentized"] = inf.resid_studentized_external
        ref["cooks"] = inf.cooks_distance[0]
        ref["dffits"] = inf.dffits[0]
        hat = inf.hat_matrix_diag
    ref["vif"] = [variance_inflation_factor(X, j) for j in range(3)]
    bp = dx.het_breuschpagan(e, X); ref["bp"] = bp
    wh = dx.het_white(e, X); ref["white"] = wh
    bg = dx.acorr_breusch_godfrey(r, nlags=2) if not weights else None
    lb = acorr_ljungbox(e, lags=[10], return_df=True)
    ref["lb"] = [lb["lb_stat"].iloc[0], lb["lb_pvalue"].iloc[0]]
    resetf = None
    press = float(np.sum((e / (1 - hat)) ** 2))
    ref["press"] = press
    sst = float(np.sum(w * (y - np.average(y, weights=w)) ** 2)) if weights else float(np.sum((y - y.mean()) ** 2))
    ref["pred_r2"] = 1 - press / sst
    gp = r.get_prediction(X, weights=1.0 / w if weights else None) if False else r.get_prediction(X)
    if not weights:
        sf = gp.summary_frame(alpha=0.05)
        ref["mean_lower"] = sf["mean_ci_lower"]; ref["mean_upper"] = sf["mean_ci_upper"]
        ref["pred_lower"] = sf["obs_ci_lower"]; ref["pred_upper"] = sf["obs_ci_upper"]
        ref["bg"] = bg
        rs = r.get_robustcov_results if False else None
        from statsmodels.stats.diagnostic import linear_reset
        t = linear_reset(r, power=3, test_type="fitted", use_f=True)
        ref["reset"] = [t.fvalue, t.pvalue]
        sx = x.std(axis=0, ddof=1); ref["stdcoef"] = r.params[1:] * sx / y.std(ddof=1)
    out["ref"] = ref
    return out


def emit_ols(c):
    t = c["tag"]; ref = c["ref"]
    s = [f"  {{ // {t}", f"    const std::vector<double> y = {lit(c['y'])};", f"    const std::vector<double> x = {lit(c['x'])};"]
    w = c["w"]
    s.append(f"    const std::vector<double> w = {lit(w)};")
    s.append(f"    check_ols(\"{t}\", y, x, w, {c['n']}, Ref{{")
    def f(k): return lit(ref[k]) if k in ref else "{}"
    keys = ["leverage", "standardized", "studentized", "cooks", "dffits", "vif", "bp", "white", "lb", "mean_lower", "mean_upper", "pred_lower", "pred_upper", "bg", "reset", "stdcoef"]
    s.append("      " + ",\n      ".join(f(k) for k in keys) + f",\n      {float(ref['press'])!r}, {float(ref['pred_r2'])!r}}});")
    s.append("  }")
    return "\n".join(s)


def case_glm(tag, seed, n, family):
    rng = np.random.default_rng(seed)
    x = rng.normal(size=(n, 2)); eta = 0.3 + 0.6 * x[:, 0] - 0.4 * x[:, 1]
    if family == "poisson":
        y = rng.poisson(np.exp(eta)).astype(float); fam = sm.families.Poisson()
    else:
        y = (rng.uniform(size=n) < 1 / (1 + np.exp(-eta))).astype(float); fam = sm.families.Binomial()
    X = sm.add_constant(x)
    r = sm.GLM(y, X, family=fam).fit(); i = r.get_influence()
    mu = r.mu
    ref = {"pearson": r.resid_pearson, "deviance": r.resid_deviance, "leverage": i.hat_matrix_diag, "cooks": i.cooks_distance[0],
           "standardized": i.resid_studentized, "wald": (r.params / r.bse) ** 2, "pearson_chi2": r.pearson_chi2,
           "lr": r.null_deviance - r.deviance, "deviance_stat": r.deviance}
    from statsmodels.stats.outliers_influence import variance_inflation_factor as vf
    ref["vif"] = [vf(X, j) for j in range(3)]
    if family == "poisson":
        z = ((y - mu) ** 2 - y) / mu
        a = sm.OLS(z, mu).fit()
        ref["od"] = [a.tvalues[0], a.pvalues[0] / 2 if a.tvalues[0] > 0 else 1 - a.pvalues[0] / 2]
    return {"y": y, "x": x.ravel(), "tag": tag, "n": n, "family": family, "ref": ref}


def emit_glm(c):
    ref = c["ref"]; t = c["tag"]
    keys = ["pearson", "deviance", "leverage", "cooks", "standardized", "wald", "vif"]
    s = [f"  {{ // {t}", f"    const std::vector<double> y = {lit(c['y'])};", f"    const std::vector<double> x = {lit(c['x'])};"]
    s.append(f'    check_glm("{t}", {"true" if c["family"] == "poisson" else "false"}, y, x, {c["n"]}, GRef{{')
    s.append("      " + ",\n      ".join(lit(ref[k]) for k in keys) + f",\n      {float(ref['pearson_chi2'])!r}, {float(ref['lr'])!r}, {float(ref['deviance_stat'])!r}, " + (lit(ref["od"]) if "od" in ref else "{}") + "});")
    s.append("  }")
    return "\n".join(s)


def case_diag(seed, n):
    rng = np.random.default_rng(seed)
    return None


ols_cases = [case_ols("least squares, 30 rows", 7, 30, False), case_ols("weighted least squares, 25 rows", 11, 25, True)]
glm_cases = [case_glm("poisson, 40 rows", 3, 40, "poisson"), case_glm("binomial, 60 rows", 5, 60, "binomial")]

HEADER = r'''// Generated by reference/make_regression_report_reference.py: do not edit by hand.
//
// ols_report, glm_report and the diagnostics they use, against the values statsmodels gives for the same fixed data: leverage, Cook's distance,
// standardised and studentised residuals, DFFITS, variance inflation, the Breusch-Pagan, White, Breusch-Godfrey, RESET and Ljung-Box tests,
// prediction intervals, Pearson and deviance residuals, Wald and likelihood-ratio statistics. A value that moves by more than the tolerance
// means a calculation has changed.
#include <pluss/ma.h>

#include <cmath>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

namespace {

using pluss::ScalarType;
using pluss::Series;
namespace reg = pluss::subsp::stats::regression;

const auto cfg = pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);
Series vec(const std::vector<double>& d) { return pluss::make_series(d, {static_cast<std::int64_t>(d.size())}, cfg); }
Series mat(const std::vector<double>& d, std::int64_t r, std::int64_t c) { return pluss::make_series(d, {r, c}, cfg); }
std::vector<double> items(const Series& s) { return s.to(ScalarType::Float64).reshape({-1}).items<double>(); }

int failures = 0;
bool same(double a, double b, double tol) {
  if (std::isnan(a) || std::isnan(b)) return std::isnan(a) && std::isnan(b);
  return std::abs(a - b) <= tol * std::abs(b) + 1e-12;
}
void num(const std::string& what, double mine, double ref, double tol = 1e-7) {
  if (!same(mine, ref, tol)) { ++failures; std::cerr << "MISMATCH " << what << ": " << mine << " against " << ref << "\n"; }
}
void vecs(const std::string& what, const std::vector<double>& mine, const std::vector<double>& ref, double tol = 1e-7) {
  if (ref.empty()) return;
  if (mine.size() != ref.size()) { ++failures; std::cerr << "MISMATCH " << what << ": different lengths\n"; return; }
  for (std::size_t i = 0; i < ref.size(); ++i) num(what + "[" + std::to_string(i) + "]", mine[i], ref[i], tol);
}
void test(const std::string& what, const reg::OLSReport::Test& t, const std::vector<double>& ref) {}

struct Ref {
  std::vector<double> leverage, standardized, studentized, cooks, dffits, vif, bp, white, lb, mean_lower, mean_upper, pred_lower, pred_upper, bg, reset, stdcoef;
  double press, pred_r2;
};

struct GRef {
  std::vector<double> pearson, deviance, leverage, cooks, standardized, wald, vif;
  double pearson_chi2, lr, deviance_stat;
  std::vector<double> od;
};

void check_ols(const std::string& tag, const std::vector<double>& y, const std::vector<double>& x, const std::vector<double>& w, std::int64_t n, const Ref& r) {
  reg::OLSOptions options;
  if (!w.empty()) options.weights = vec(w);
  const auto X = mat(x, n, 2);
  const auto Y = vec(y);
  const auto fit = reg::ols_fit(Y, X, options, cfg);
  const auto rep = reg::ols_report(fit, Y, X, options);
  vecs(tag + " leverage", items(rep.leverage), r.leverage);
  vecs(tag + " standardized", items(rep.standardized_residuals), r.standardized);
  vecs(tag + " studentized", items(rep.studentized_residuals), r.studentized);
  vecs(tag + " cooks", items(rep.cooks_distance), r.cooks);
  vecs(tag + " dffits", items(rep.dffits), r.dffits);
  vecs(tag + " vif", items(rep.vif), r.vif);
  if (!r.bp.empty()) {
    num(tag + " bp lm", rep.breusch_pagan.statistic, r.bp[0]); num(tag + " bp p", rep.breusch_pagan.p_value, r.bp[1]);
    num(tag + " bp f", rep.breusch_pagan.f_statistic, r.bp[2]); num(tag + " bp fp", rep.breusch_pagan.f_p_value, r.bp[3]);
  }
  if (!r.white.empty()) {
    num(tag + " white lm", rep.white.statistic, r.white[0]); num(tag + " white p", rep.white.p_value, r.white[1]);
    num(tag + " white f", rep.white.f_statistic, r.white[2]); num(tag + " white fp", rep.white.f_p_value, r.white[3]);
  }
  if (!r.lb.empty()) { num(tag + " lb", rep.ljung_box.statistic, r.lb[0]); num(tag + " lb p", rep.ljung_box.p_value, r.lb[1]); }
  vecs(tag + " mean lower", items(rep.mean_lower), r.mean_lower);
  vecs(tag + " mean upper", items(rep.mean_upper), r.mean_upper);
  vecs(tag + " pred lower", items(rep.predict_lower), r.pred_lower);
  vecs(tag + " pred upper", items(rep.predict_upper), r.pred_upper);
  if (!r.bg.empty()) {
    reg::OLSReportOptions ro; ro.lags = 2;
    const auto rep2 = reg::ols_report(fit, Y, X, options, ro);
    num(tag + " bg lm", rep2.breusch_godfrey.statistic, r.bg[0]); num(tag + " bg p", rep2.breusch_godfrey.p_value, r.bg[1]);
    num(tag + " bg f", rep2.breusch_godfrey.f_statistic, r.bg[2]); num(tag + " bg fp", rep2.breusch_godfrey.f_p_value, r.bg[3]);
  }
  if (!r.reset.empty()) { num(tag + " reset f", rep.reset.f_statistic, r.reset[0]); num(tag + " reset p", rep.reset.f_p_value, r.reset[1]); }
  if (!r.stdcoef.empty()) {
    const auto sc = items(rep.standardized_coefficients);
    num(tag + " stdcoef[0] is NaN", std::isnan(sc[0]) ? 0.0 : 1.0, 0.0);
    num(tag + " stdcoef[1]", sc[1], r.stdcoef[0]); num(tag + " stdcoef[2]", sc[2], r.stdcoef[1]);
  }
  num(tag + " press", rep.press, r.press); num(tag + " predicted r2", rep.predicted_rsquared, r.pred_r2);
}

void check_glm(const std::string& tag, bool poisson, const std::vector<double>& y, const std::vector<double>& x, std::int64_t n, const GRef& r) {
  reg::GLMOptions options;
  options.family = poisson ? reg::GLMFamily::Poisson : reg::GLMFamily::Binomial;
  const auto X = mat(x, n, 2);
  const auto Y = vec(y);
  const auto fit = reg::glm_fit(Y, X, options, cfg);
  const auto rep = reg::glm_report(fit, Y, X, options);
  vecs(tag + " pearson", items(rep.pearson_residuals), r.pearson);
  vecs(tag + " deviance residuals", items(rep.deviance_residuals), r.deviance);
  vecs(tag + " leverage", items(rep.leverage), r.leverage);
  vecs(tag + " cooks", items(rep.cooks_distance), r.cooks);
  vecs(tag + " standardized", items(rep.standardized_residuals), r.standardized);
  vecs(tag + " wald", items(rep.wald_chi2), r.wald, 1e-5);  // the fit stops at a tolerance of 1e-8 on the coefficients
  vecs(tag + " vif", items(rep.vif), r.vif);
  num(tag + " pearson chi2", rep.pearson_chi2, r.pearson_chi2);
  num(tag + " likelihood ratio", rep.likelihood_ratio.statistic, r.lr);
  num(tag + " deviance", rep.deviance_fit.statistic, r.deviance_stat);
  if (!r.od.empty()) { num(tag + " overdispersion t", rep.overdispersion.statistic, r.od[0]); num(tag + " overdispersion p", rep.overdispersion.p_value, r.od[1]); }
}

}  // namespace

int main() {
  try {
'''
FOOTER = r'''  } catch (const std::exception& e) {
    std::cerr << "error: " << e.what() << "\n";
    return 1;
  }
  if (failures) { std::cerr << failures << " mismatches\n"; return 1; }
  std::cout << "regression report reference test passed\n";
  return 0;
}
'''
if __name__ == "__main__":
    body = "\n".join(emit_ols(c) for c in ols_cases) + "\n" + "\n".join(emit_glm(c) for c in glm_cases) + "\n"
    text = HEADER + body + FOOTER
    text = text.replace("void test(const std::string& what, const reg::OLSReport::Test& t, const std::vector<double>& ref) {}\n", "")
    OUT.write_text(text)
    print("wrote", OUT)
