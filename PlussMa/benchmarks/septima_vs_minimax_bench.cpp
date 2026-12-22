// Septima (PlussMa) against Minimax (PlussAI) on many-parameter problems, with the MATLAB fmincon/fminunc rows produced by
// septima_vs_fmincon.m from the same dumped data. Prints one JSON object per solve:
//   {lib,case,ms,objective,iterations,evals,ok,viol,grad}
// Cases: sqrt_fit_<n> (NaN value and gradient for x < 0, same start and step as log_barrier), rosenbrock_<n> (unconstrained), simplex_ls_<n> (least squares on the probability simplex: sum x = 1, x >= 0),
// log_barrier_<n> (the objective is NaN for x <= 0; starting at 2 with Adam step 3 the first step lands at -1, where the objective is NaN).
//   septima_vs_minimax_bench run <dir>      dump <dir>
#include <pluss/pluss.h>
#include <pluss/nn.h>
#include <pluss/subsp/math/diff.h>
#include <pluss/subsp/math/optim.h>

#include <chrono>
#include <cmath>
#include <fstream>
#include <iostream>
#include <random>

namespace optim = pluss::subsp::math::optim;
namespace nno = pluss::nn::optim;
using pluss::Series;
using pluss::ScalarType;

namespace {
Series vec(const std::vector<double> &v) { return pluss::make_series(v, {static_cast<std::int64_t>(v.size())}).to(ScalarType::Float64); }
std::vector<double> host(const Series &s) { return s.to(ScalarType::Float64).items<double>(); }
double ms_since(std::chrono::steady_clock::time_point t0) { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); }
void emit(const std::string &lib, const std::string &cs, double ms, double obj, std::int64_t it, std::int64_t ev, bool ok, double viol, double grad) {
  std::cout << "{\"lib\":\"" << lib << "\",\"case\":\"" << cs << "\",\"ms\":" << ms << ",\"objective\":" << (std::isfinite(obj) ? std::to_string(obj) : "null")
            << ",\"iterations\":" << it << ",\"evals\":" << ev << ",\"ok\":" << (ok ? 1 : 0) << ",\"viol\":" << viol << ",\"grad\":" << grad << "}\n";
}
std::vector<double> read_f64(const std::string &p) {
  std::ifstream f(p, std::ios::binary); f.seekg(0, std::ios::end); const auto n = f.tellg() / 8; f.seekg(0);
  std::vector<double> v(static_cast<std::size_t>(n)); f.read(reinterpret_cast<char *>(v.data()), n * 8); return v;
}
void write_f64(const std::string &p, const std::vector<double> &v) { std::ofstream f(p, std::ios::binary); f.write(reinterpret_cast<const char *>(v.data()), v.size() * 8); }

struct Problem {
  std::string name;
  std::function<Series(const Series &)> f;
  std::vector<double> x0;
  bool simplex{false};
  std::function<double(const std::vector<double> &)> fd;  // plain double value, for reporting
};

double grad_inf(const Problem &p, const std::vector<double> &x) {
  // objective gradient by the tape at x, reported as the largest component
  const Series g = pluss::subsp::math::diff::grad([&](const Series &q) { return p.f(q); }, vec(x));
  double m = 0; for (double d : host(g)) m = std::max(m, std::abs(d)); return m;
}

void run_septima(const Problem &p, const std::string &label, optim::SeptimaOptions::Optimizer opt, double lr, std::int64_t iters, bool wolfe) {
  optim::SeptimaSolveOptions so; so.max_iterations = iters; so.step.optimizer = opt;
  so.step.adam.learning_rate = lr; so.step.lbfgs.line_search = wolfe ? optim::SeptimaOptions::LbfgsLineSearch::StrongWolfe : optim::SeptimaOptions::LbfgsLineSearch::None;
  optim::SeptimaConstraints c;
  if (p.simplex) {
    const auto n = static_cast<std::int64_t>(p.x0.size());
    c.equalities = [](const std::vector<Series> &q) { return std::vector<Series>{q[0].sum() - 1.0}; };
    c.lbs = {pluss::make_series(std::vector<double>(p.x0.size(), 0.0), {n}).to(ScalarType::Float64)};
  }
  const auto t0 = std::chrono::steady_clock::now();
  try {
    auto r = optim::septima([&](const Series &x) { return p.f(x); }, vec(p.x0), so, c);
    const auto x = host(r.params[0]);
    emit(label, p.name, ms_since(t0), p.fd(x), r.iteration, r.function_evaluations, r.exit_flag == optim::SeptimaExitFlag::Converged, r.constraint_violation, r.gradient_inf_norm);
    std::cerr << p.name << " " << label << ": " << r.message << "\n";
  } catch (const pluss::Error &e) { std::cerr << p.name << " " << label << " error: " << e.message() << "\n"; emit(label, p.name, ms_since(t0), std::nan(""), 0, 0, false, std::nan(""), std::nan("")); }
}

void run_minimax(const Problem &p, double lr, std::int64_t iters) {
  Series x = vec(p.x0);
  nno::MinimaxOptions mo; mo.learning_rate = lr; mo.primal_method = nno::MinimaxPrimalMethod::Adam;
  nno::MinimaxConstraints mc;
  if (p.simplex) {
    mc.equalities = [](const std::vector<Series> &q) { return std::vector<Series>{q[0].sum() - 1.0}; };
    mc.lower_bounds = {pluss::make_series(std::vector<double>(p.x0.size(), 0.0), {static_cast<std::int64_t>(p.x0.size())}).to(ScalarType::Float64)};
    mo.dual_learning_rate = 1.0; mo.equality_penalty = 10.0;
  }
  const auto t0 = std::chrono::steady_clock::now();
  try {
    nno::Minimax opt({&x}, mo, mc);
    for (std::int64_t k = 0; k < iters; ++k) {
      auto t = pluss::subsp::math::diff::trace(x, true);
      auto loss = p.f(t.value()); t.clear(); opt.report_objective(loss.item<double>()); loss.reverse(); opt.step();
    }
    const auto xs = host(x);
    double viol = 0; if (p.simplex) { double s = 0, neg = 0; for (double v : xs) { s += v; neg = std::max(neg, -v); } viol = std::max(std::abs(s - 1.0), neg); }
    emit("pluss Minimax Adam", p.name, ms_since(t0), p.fd(xs), iters, iters, false, viol, grad_inf(p, xs));
  } catch (const pluss::Error &e) { std::cerr << p.name << " Minimax error: " << e.message() << "\n"; emit("pluss Minimax Adam", p.name, ms_since(t0), std::nan(""), 0, 0, false, std::nan(""), std::nan("")); }
}
} // namespace

int main(int argc, char **argv) {
  if (argc < 3) { std::cerr << "usage: septima_vs_minimax_bench dump|run <dir>\n"; return 2; }
  const std::string mode = argv[1], dir = argv[2];
  std::mt19937_64 rng(20261223); std::normal_distribution<double> nd;
  std::vector<Problem> probs;
  for (int n : {10, 100, 1000}) {
    Problem p; p.name = "rosenbrock_" + std::to_string(n);
    p.f = [](const Series &x) { const auto n = x.numel(); auto a = x.slice(0, 0, n - 1), b = x.slice(0, 1, n); return ((1.0 - a).square() + 100.0 * (b - a.square()).square()).sum(); };
    p.fd = [](const std::vector<double> &x) { double s = 0; for (size_t i = 0; i + 1 < x.size(); ++i) s += (1 - x[i]) * (1 - x[i]) + 100 * std::pow(x[i + 1] - x[i] * x[i], 2); return s; };
    p.x0.assign(n, 0.0); for (int i = 0; i < n; ++i) p.x0[i] = (i % 2 == 0) ? -1.2 : 1.0;
    probs.push_back(p);
  }
  for (int n : {50, 200, 500}) {
    Problem p; p.name = "simplex_ls_" + std::to_string(n); p.simplex = true;
    const int m = 2 * n; std::vector<double> A(static_cast<size_t>(m) * n), b(m);
    const std::string fa = dir + "/simplex_A_" + std::to_string(n) + ".f64", fb = dir + "/simplex_b_" + std::to_string(n) + ".f64";
    if (mode == "dump") { for (auto &v : A) v = nd(rng); for (auto &v : b) v = nd(rng); write_f64(fa, A); write_f64(fb, b); continue; }
    A = read_f64(fa); b = read_f64(fb);
    auto As = pluss::make_series(A, {m, n}).to(ScalarType::Float64); auto bs = vec(b);
    p.f = [As, bs](const Series &x) { return (As.matmul(x) - bs).square().sum(); };
    p.fd = [A, b, m, n](const std::vector<double> &x) { double s = 0; for (int i = 0; i < m; ++i) { double r = -b[i]; for (int j = 0; j < n; ++j) r += A[static_cast<size_t>(i) * n + j] * x[j]; s += r * r; } return s; };
    p.x0.assign(n, 1.0 / n); probs.push_back(p);
  }
  for (int n : {100, 1000}) {
    Problem p; p.name = "log_barrier_" + std::to_string(n);
    p.f = [](const Series &x) { return (0.5 * x.square() - x.log()).sum(); };   // minimum at x = 1; NaN for x <= 0
    p.fd = [](const std::vector<double> &x) { double s = 0; for (double v : x) s += 0.5 * v * v - std::log(v); return s; };
    p.x0.assign(n, 2.0); probs.push_back(p);
  }
  for (int n : {100, 1000}) {
    Problem p; p.name = "sqrt_fit_" + std::to_string(n);
    p.f = [](const Series &x) { return (x.sqrt() - 1.0).square().sum(); };   // minimum at x = 1; NaN value and gradient for x < 0
    p.fd = [](const std::vector<double> &x) { double s = 0; for (double v : x) s += std::pow(std::sqrt(v) - 1.0, 2); return s; };
    p.x0.assign(n, 2.0); probs.push_back(p);
  }
  if (mode == "dump") return 0;
  for (auto &p : probs) {
    const bool big = p.x0.size() >= 1000;
    const std::int64_t iters = big ? 2000 : 1000;
    run_septima(p, "pluss septima L-BFGS", optim::SeptimaOptions::Optimizer::Lbfgs, 1.0, iters, true);
    run_septima(p, "pluss septima Adam", optim::SeptimaOptions::Optimizer::Adam, (p.name.rfind("log_", 0) == 0 || p.name.rfind("sqrt_", 0) == 0) ? 3.0 : 0.01, iters, false);
    run_minimax(p, (p.name.rfind("log_", 0) == 0 || p.name.rfind("sqrt_", 0) == 0) ? 3.0 : 0.01, iters);
  }
}
