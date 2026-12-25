// Reads the cases that regression_report_parity.py writes, runs the classification report, ols_report and glm_report on them, and prints
// every quantity it compares, one line per quantity: "<case> <quantity> <values...>". Usage: regression_report_parity <cases file>
#include <pluss/ma.h>

#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace {
using pluss::ScalarType;
using pluss::Series;
namespace reg = pluss::subsp::stats::regression;
namespace cls = pluss::subsp::stats::classification;

const auto cfg = pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);
Series vec(const std::vector<double>& d) { return pluss::make_series(d, {static_cast<std::int64_t>(d.size())}, cfg); }
Series mat(const std::vector<double>& d, std::int64_t r, std::int64_t c) { return pluss::make_series(d, {r, c}, cfg); }
std::vector<double> items(const Series& s) { return s.to(ScalarType::Float64).reshape({-1}).items<double>(); }

std::string current;
void out(const std::string& name, const std::vector<double>& v) {
  std::cout << current << ' ' << name << std::setprecision(17);
  for (double x : v) std::cout << ' ' << x;
  std::cout << '\n';
}
void out(const std::string& name, const Series& s) { out(name, items(s)); }
void out(const std::string& name, double v) { out(name, std::vector<double>{v}); }
void test(const std::string& name, const pluss::subsp::stats::diagnostics::TestResult& t) {
  out(name + ".statistic", t.statistic); out(name + ".df", t.df); out(name + ".p", t.p_value);
  out(name + ".f", t.f_statistic); out(name + ".fp", t.f_p_value);
}
void test(const std::string& name, const cls::TestResult& t) { out(name + ".statistic", t.statistic); out(name + ".df", t.df); out(name + ".p", t.p_value); }

struct Case {
  std::string kind, name, family;
  std::int64_t rows = 0, cols = 0;
  std::map<std::string, std::vector<double>> data;
};
}  // namespace

int main(int argc, char** argv) {
  if (argc < 2) { std::cerr << "usage: regression_report_parity <cases file>\n"; return 2; }
  std::ifstream in(argv[1]);
  std::vector<Case> cases;
  std::string line;
  while (std::getline(in, line)) {
    std::istringstream ss(line);
    std::string word;
    ss >> word;
    if (word == "case") { Case c; ss >> c.kind >> c.name >> c.family >> c.rows >> c.cols; cases.push_back(c); }
    else if (!word.empty()) { std::vector<double> v; double x; while (ss >> x) v.push_back(x); cases.back().data[word] = v; }
  }
  for (const auto& c : cases) {
    current = c.name;
    if (c.kind == "classification") {
      const auto r = cls::report(vec(c.data.at("y")), mat(c.data.at("p"), c.rows, c.cols));
      out("confusion", r.confusion);
      for (const auto& [n, s] : std::vector<std::pair<std::string, Series>>{
               {"precision", r.precision}, {"recall", r.recall}, {"f1", r.f1}, {"jaccard", r.jaccard}, {"auc", r.auc},
               {"average_precision", r.average_precision}, {"class_brier", r.class_brier}, {"ks", r.ks}, {"specificity", r.specificity},
               {"npv", r.npv}, {"fisher_p_value", r.fisher_p_value}, {"recall_lower", r.recall_lower}, {"recall_upper", r.recall_upper},
               {"class_mcc", r.class_mcc}}) out(n, s);
      for (const auto& [n, v] : std::vector<std::pair<std::string, double>>{
               {"accuracy", r.accuracy}, {"accuracy_lower", r.accuracy_lower}, {"accuracy_upper", r.accuracy_upper},
               {"accuracy_p_value", r.accuracy_p_value}, {"balanced_accuracy", r.balanced_accuracy}, {"mcc", r.mcc}, {"kappa", r.kappa},
               {"kappa_quadratic", r.kappa_quadratic}, {"kappa_std_error", r.kappa_std_error}, {"kappa_z", r.kappa_z},
               {"kappa_p_value", r.kappa_p_value}, {"top_k_accuracy", r.top_k_accuracy}, {"log_loss", r.log_loss}, {"brier", r.brier},
               {"macro_auc", r.macro_auc}, {"hand_till_auc", r.hand_till_auc}, {"expected_calibration_error", r.expected_calibration_error},
               {"macro_f1", r.macro.f1}, {"weighted_f1", r.weighted.f1}}) out(n, v);
      test("independence", r.independence); test("symmetry", r.symmetry); test("calibration", r.calibration);
    } else if (c.kind == "ols") {
      reg::OLSOptions options;
      if (c.data.count("w") && !c.data.at("w").empty()) options.weights = vec(c.data.at("w"));
      const auto X = mat(c.data.at("x"), c.rows, c.cols);
      const auto Y = vec(c.data.at("y"));
      const auto fit = reg::ols_fit(Y, X, options, cfg);
      const auto rep = reg::ols_report(fit, Y, X, options);
      out("leverage", rep.leverage); out("standardized", rep.standardized_residuals); out("studentized", rep.studentized_residuals);
      out("cooks", rep.cooks_distance); out("dffits", rep.dffits); out("vif", rep.vif);
      test("bp", rep.breusch_pagan); test("white", rep.white);
      out("lb.statistic", rep.ljung_box.statistic); out("lb.p", rep.ljung_box.p_value);
      out("mean_lower", rep.mean_lower); out("mean_upper", rep.mean_upper); out("pred_lower", rep.predict_lower); out("pred_upper", rep.predict_upper);
      reg::OLSReportOptions ro; ro.lags = 2;
      test("bg", reg::ols_report(fit, Y, X, options, ro).breusch_godfrey);
      out("reset.f", rep.reset.f_statistic); out("reset.fp", rep.reset.f_p_value);
      out("stdcoef", rep.standardized_coefficients); out("press", rep.press); out("pred_r2", rep.predicted_rsquared);
    } else {
      reg::GLMOptions options;
      options.family = c.family == "poisson" ? reg::GLMFamily::Poisson : reg::GLMFamily::Binomial;
      const auto X = mat(c.data.at("x"), c.rows, c.cols);
      const auto Y = vec(c.data.at("y"));
      const auto fit = reg::glm_fit(Y, X, options, cfg);
      const auto rep = reg::glm_report(fit, Y, X, options);
      out("pearson", rep.pearson_residuals); out("deviance_residuals", rep.deviance_residuals); out("leverage", rep.leverage);
      out("cooks", rep.cooks_distance); out("standardized", rep.standardized_residuals); out("wald", rep.wald_chi2); out("vif", rep.vif);
      out("pearson_chi2", rep.pearson_chi2); out("lr", rep.likelihood_ratio.statistic); out("deviance", rep.deviance_fit.statistic);
      out("od.t", rep.overdispersion.statistic); out("od.p", rep.overdispersion.p_value);
    }
  }
}
