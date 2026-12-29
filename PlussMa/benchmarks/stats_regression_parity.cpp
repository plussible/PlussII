// Fits ordinary and generalised linear models on the cases of a file written by stats_regression_parity.R, so the R run
// and this run use the same data.
//
//   stats_regression_parity <cases file> <output file>
//
// Case line:   <id> <ols|glm> <numbers...> | <response> | <predictors, row by row> | <weights> | <offset>
// Output line: <id> <name> <values...>   (a fit that raises pluss::Error prints <id> ERR and the message)
#include <pluss/ma.h>

#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace reg = pluss::subsp::stats::regression;

namespace {

std::vector<double> numbers(const std::string& s) {
  std::istringstream in(s);
  std::vector<double> v;
  std::string t;
  while (in >> t) v.push_back(std::stod(t));
  return v;
}

pluss::Series vec(const std::vector<double>& v) {
  return pluss::make_series(v, {static_cast<std::int64_t>(v.size())}).to(pluss::ScalarType::Float64);
}

std::vector<double> host(const pluss::Series& s) {
  if (!s.defined()) return {};
  return s.to(pluss::pCPU, pluss::ScalarType::Float64).contiguous().host<double>().array().data;
}

struct Out {
  std::ofstream f;
  std::string id;
  void put(const char* name, const std::vector<double>& v) {
    f << id << ' ' << name << std::setprecision(17);
    for (double x : v) f << ' ' << x;
    f << '\n';
  }
  void put(const char* name, double v) { put(name, std::vector<double>{v}); }
  void put(const char* name, const pluss::Series& s) { put(name, host(s)); }
};

void run(Out& o, const std::string& kind, const std::vector<double>& a, const std::vector<double>& y,
         const std::vector<double>& xv, const std::vector<double>& w, const std::vector<double>& off) {
  const auto cols = static_cast<std::int64_t>(a[0]);
  const auto rows = static_cast<std::int64_t>(y.size());
  const auto x = pluss::make_series(xv, {rows, cols}).to(pluss::ScalarType::Float64);
  if (kind == "ols") {
    reg::OLSOptions opt;
    opt.covariance = static_cast<reg::OLSCovarianceType>(static_cast<int>(a[1]));
    opt.add_intercept = a[2] != 0;
    if (!w.empty()) opt.weights = vec(w);
    const auto f = reg::ols_fit(vec(y), x, opt);
    o.put("coef", f.coefficients); o.put("se", f.std_errors); o.put("t", f.t_values); o.put("p", f.p_values);
    o.put("ci", f.conf_int); o.put("fitted", f.fitted_values); o.put("resid", f.residuals);
    o.put("rsq", f.rsquared); o.put("adjrsq", f.adj_rsquared); o.put("f", f.f_stat); o.put("fp", f.f_pvalue);
    o.put("sse", f.sse); o.put("ssr", f.ssr); o.put("sst", f.sst); o.put("mse", f.mse);
    o.put("loglik", f.log_likelihood); o.put("aic", f.aic); o.put("bic", f.bic); o.put("dw", f.durbin_watson);
    o.put("skew", f.skewness); o.put("kurt", f.kurtosis); o.put("jb", f.jarque_bera);
    o.put("dfm", static_cast<double>(f.df_model)); o.put("dfr", static_cast<double>(f.df_resid));
    if (a.size() > 3 && a[3] != 0) {
      const auto r = reg::ols_report(f, vec(y), x, opt);
      o.put("leverage", r.leverage); o.put("rstandard", r.standardized_residuals); o.put("rstudent", r.studentized_residuals);
      o.put("cooks", r.cooks_distance); o.put("dffits", r.dffits); o.put("vif", r.vif); o.put("press", r.press);
      o.put("mean_lo", r.mean_lower); o.put("mean_hi", r.mean_upper); o.put("pred_lo", r.predict_lower); o.put("pred_hi", r.predict_upper);
      o.put("bp_stat", r.breusch_pagan.statistic); o.put("bp_p", r.breusch_pagan.p_value);
    }
  } else {
    reg::GLMOptions opt;
    opt.family = static_cast<reg::GLMFamily>(static_cast<int>(a[1]));
    opt.link = static_cast<reg::GLMLink>(static_cast<int>(a[2]));
    opt.add_intercept = a[3] != 0;
    opt.tol = 1e-12;
    if (!w.empty()) opt.weights = vec(w);
    if (!off.empty()) opt.offset = vec(off);
    const auto f = reg::glm_fit(vec(y), x, opt);
    o.put("coef", f.coefficients); o.put("se", f.std_errors); o.put("z", f.z_values); o.put("p", f.p_values);
    o.put("ci", f.conf_int); o.put("fitted", f.fitted_values); o.put("eta", f.linear_predictor);
    o.put("deviance", f.deviance); o.put("null_deviance", f.null_deviance); o.put("loglik", f.log_likelihood);
    o.put("aic", f.aic); o.put("bic", f.bic); o.put("dispersion", f.dispersion);
    o.put("dfr", static_cast<double>(f.df_resid)); o.put("converged", f.converged ? 1.0 : 0.0);
    if (a.size() > 4 && a[4] != 0) {
      const auto r = reg::glm_report(f, vec(y), x, opt);
      o.put("pearson_resid", r.pearson_residuals); o.put("deviance_resid", r.deviance_residuals);
      o.put("leverage", r.leverage); o.put("rstandard", r.standardized_residuals); o.put("cooks", r.cooks_distance);
      o.put("pearson_chi2", r.pearson_chi2);
    }
  }
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 3) { std::cerr << "usage: stats_regression_parity <cases> <output>\n"; return 2; }
  std::ifstream in(argv[1]);
  Out out{std::ofstream(argv[2]), ""};
  std::string line;
  while (std::getline(in, line)) {
    if (line.empty()) continue;
    std::vector<std::string> parts;
    std::string cur;
    for (char c : line) { if (c == '|') { parts.push_back(cur); cur.clear(); } else cur += c; }
    parts.push_back(cur);
    parts.resize(std::max<std::size_t>(parts.size(), 5));
    std::istringstream head(parts[0]);
    std::string kind, t, rest;
    head >> out.id >> kind;
    while (head >> t) rest += t + " ";
    try {
      run(out, kind, numbers(rest), numbers(parts[1]), numbers(parts[2]), numbers(parts[3]), numbers(parts[4]));
    } catch (const pluss::Error& e) {
      out.f << out.id << " ERR " << e.message() << '\n';
    }
  }
  return 0;
}
