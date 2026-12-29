// Runs the time-series tools of pluss::subsp::stats::ts on the cases of a file written by stats_ts_parity.R, so the R run
// and this run use the same data.
//
//   stats_ts_parity <cases file> <output file>
//
// Case line:   <id> <tool> <numbers...> | <series>
// Output line: <id> <name> <values...>   (a call that raises pluss::Error prints <id> ERR and the message)
#include <pluss/ma.h>

#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace ts = pluss::subsp::stats::ts;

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

void run(Out& o, const std::string& tool, const std::vector<double>& a, const std::vector<double>& x) {
  const auto y = vec(x);
  if (tool == "acf") {
    ts::AcfOptions p; p.max_lag = static_cast<std::int64_t>(a[0]); p.norm = a[1] != 0 ? ts::AcfNorm::Unbiased : ts::AcfNorm::Biased; p.demean = a[2] != 0;
    o.put("acf", ts::acf(y, p));
  } else if (tool == "pacf") {
    ts::PacfOptions p; p.max_lag = static_cast<std::int64_t>(a[0]); p.norm = a[1] != 0 ? ts::AcfNorm::Unbiased : ts::AcfNorm::Biased; p.demean = a[2] != 0;
    o.put("pacf", ts::pacf(y, p));
  } else if (tool == "ljung_box") {
    ts::LjungBoxOptions p; p.lags = {static_cast<std::int64_t>(a[0])}; p.model_df = static_cast<std::int64_t>(a[1]);
    const auto r = ts::ljung_box(y, p);
    o.put("stat", r.stat); o.put("p", r.pvalue); o.put("dof", r.dof);
  } else if (tool == "arch_lm") {
    ts::ArchLmOptions p; p.lags = static_cast<std::int64_t>(a[0]);
    const auto r = ts::arch_lm(y, p);
    o.put("stat", r.stat); o.put("p", r.pvalue); o.put("dof", static_cast<double>(r.dof));
  } else if (tool == "adf") {
    ts::AdfOptions p; p.lags = static_cast<std::int64_t>(a[0]); p.model = static_cast<ts::AdfModel>(static_cast<int>(a[1]));
    const auto r = ts::adf_test(y, p);
    o.put("stat", r.stat);
  } else if (tool == "kpss") {
    ts::KpssOptions p; p.lags = static_cast<std::int64_t>(a[0]); p.trend = a[1] != 0;
    const auto r = ts::kpss_test(y, p);
    o.put("stat", r.stat); o.put("long_run_var", r.long_run_var);
  } else if (tool == "decompose") {
    ts::DecomposeOptions p; p.model = a[1] != 0 ? ts::DecomposeModel::Multiplicative : ts::DecomposeModel::Additive;
    const auto r = ts::decompose(y, static_cast<std::int64_t>(a[0]), p);
    o.put("trend", r.trend); o.put("seasonal", r.seasonal); o.put("resid", r.residual);
  } else if (tool == "arima") {
    ts::ArimaOptions p;
    p.ar_order = static_cast<std::int64_t>(a[0]); p.diff_order = static_cast<std::int64_t>(a[1]); p.ma_order = static_cast<std::int64_t>(a[2]);
    p.demean = a[3] != 0;
    const auto f = ts::Arima::fit_mle(y, p);
    o.put("ar", f.ar); o.put("ma", f.ma);
    double ar_sum = 0.0;
    for (double c : f.ar) ar_sum += c;
    // the constant of the model is c / (1 - sum of the autoregressive weights); with no differencing the sample mean removed first is added
    o.put("level", (p.diff_order == 0 ? f.mean : 0.0) + f.intercept / (1.0 - ar_sum));
    o.put("sigma2", f.sigma * f.sigma); o.put("loglik", f.loglik(y));
    const auto b = f.interval(static_cast<std::int64_t>(a[4]), y, 0.95);
    o.put("forecast", b.mean); o.put("se", b.se); o.put("lower", b.lower); o.put("upper", b.upper);
  } else if (tool == "sarima") {
    ts::SarimaOptions p;
    p.p = static_cast<std::int64_t>(a[0]); p.d = static_cast<std::int64_t>(a[1]); p.q = static_cast<std::int64_t>(a[2]);
    p.P = static_cast<std::int64_t>(a[3]); p.D = static_cast<std::int64_t>(a[4]); p.Q = static_cast<std::int64_t>(a[5]);
    p.s = static_cast<std::int64_t>(a[6]); p.demean = a[7] != 0;
    const auto f = ts::Sarima::fit_mle(y, p);
    o.put("ar", f.core.ar); o.put("ma", f.core.ma); o.put("sar", f.core.sar); o.put("sma", f.core.sma);
    o.put("sigma2", f.core.sigma * f.core.sigma); o.put("loglik", f.loglik(y));
    const auto b = f.interval(static_cast<std::int64_t>(a[8]), y, 0.95);
    o.put("forecast", b.mean); o.put("se", b.se);
  } else {
    PLUSS_FAIL("unknown tool " + tool);
  }
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 3) { std::cerr << "usage: stats_ts_parity <cases> <output>\n"; return 2; }
  std::ifstream in(argv[1]);
  Out out{std::ofstream(argv[2]), ""};
  std::string line;
  while (std::getline(in, line)) {
    if (line.empty()) continue;
    const auto bar = line.find('|');
    std::istringstream head(line.substr(0, bar));
    std::string tool, t, rest;
    head >> out.id >> tool;
    while (head >> t) rest += t + " ";
    try {
      run(out, tool, numbers(rest), numbers(line.substr(bar + 1)));
    } catch (const pluss::Error& e) {
      out.f << out.id << " ERR " << e.message() << '\n';
    }
  }
  return 0;
}
