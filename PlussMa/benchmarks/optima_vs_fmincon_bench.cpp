// Optima against MATLAB fmincon on identical problems, starts and tolerances.
//   optima_vs_fmincon_bench dump <dir>   writes the data files the MATLAB runner reads (fixed seeds)
//   optima_vs_fmincon_bench run  <dir>   solves every case with the four Optima algorithms; one JSON object per line
// Cases: hs_* (Hock-Schittkowski style nonlinear programs), garch11_<n> (Gaussian GARCH(1,1) likelihood with
// alpha + beta <= 0.999), sv_qml_<T> (stochastic volatility, quasi-likelihood by a Kalman filter of log r^2) and
// sv_pf_<T> (the same model, bootstrap particle filter with common random numbers read from the dumped files).
// The sv cases give both solvers the same forward finite-difference gradient (step sqrt(eps) * max(|x|, 1)), so only the
// optimiser differs; hs and the plain garch11_<n> rows give Optima its automatic gradient and fmincon its default finite differences.
#include <pluss/ma.h>
#include <pluss/subsp/math/optim_fwd.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <functional>
#include <iostream>
#include <random>
#include <string>
#include <vector>

namespace optim = pluss::subsp::math::optim;
using Pack = optim::ParameterPack<pluss::Series>;
using pluss::Series;
static const auto f64 = pluss::ScalarType::Float64;

namespace {
Series sc(double v) { return pluss::make_series(v).to(f64); }
Series vec(const std::vector<double> &v) { return pluss::make_series(v, {static_cast<std::int64_t>(v.size())}).to(f64); }
Series mat(const std::vector<double> &v, std::int64_t r, std::int64_t c) { return pluss::make_series(v, {r, c}).to(f64); }
Pack pk(const std::vector<std::pair<std::string, double>> &b) {
  std::vector<Pack::Block> out;
  for (const auto &[n, v] : b) out.push_back({n, pluss::make_series(v).to(f64).reshape({1})});
  return Pack(out);
}

std::vector<double> read_f64(const std::string &path) {
  std::ifstream f(path, std::ios::binary | std::ios::ate);
  if (!f) { std::cerr << "missing " << path << "\n"; std::exit(2); }
  const auto bytes = static_cast<std::size_t>(f.tellg());
  std::vector<double> v(bytes / 8);
  f.seekg(0);
  f.read(reinterpret_cast<char *>(v.data()), static_cast<std::streamsize>(bytes));
  return v;
}
void write_f64(const std::string &path, const std::vector<double> &v) {
  std::ofstream(path, std::ios::binary).write(reinterpret_cast<const char *>(v.data()), static_cast<std::streamsize>(v.size() * 8));
}

constexpr double kPi = 3.14159265358979323846;

// ---- stochastic volatility data and likelihoods ---------------------------------------------------------------------
struct SvData { std::vector<double> r, eps, u; std::int64_t T, N; };

void dump_sv(const std::string &dir, std::int64_t T, std::int64_t N, std::uint64_t seed) {
  std::mt19937_64 rng(seed);
  std::normal_distribution<double> g(0.0, 1.0);
  std::uniform_real_distribution<double> uni(0.0, 1.0);
  const double mu = -1.0, phi = 0.95, sigma = 0.25;
  std::vector<double> r(T), eps(T * N), u(T);
  double h = mu + sigma / std::sqrt(1.0 - phi * phi) * g(rng);
  for (std::int64_t t = 0; t < T; ++t) {
    h = mu + phi * (h - mu) + sigma * g(rng);
    r[t] = std::exp(0.5 * h) * g(rng);
  }
  for (auto &v : eps) v = g(rng);
  for (auto &v : u) v = uni(rng);
  const std::string tag = std::to_string(T);
  write_f64(dir + "/sv_r_" + tag + ".f64", r);
  write_f64(dir + "/sv_eps_" + tag + ".f64", eps);
  write_f64(dir + "/sv_u_" + tag + ".f64", u);
}

// ---- reporting -------------------------------------------------------------------------------------------------------
const char *alg_name(optim::OptimaAlgorithm a) {
  switch (a) {
  case optim::OptimaAlgorithm::SequentialQP: return "pluss optima SequentialQP";
  case optim::OptimaAlgorithm::InternalProtocol: return "pluss optima InternalProtocol";
  case optim::OptimaAlgorithm::WorkingSet: return "pluss optima WorkingSet";
  default: return "pluss optima MeritMethod";
  }
}

void emit(const std::string &lib, const std::string &cs, double ms, double obj, std::int64_t it, std::int64_t evals, bool ok, double viol) {
  std::printf("{\"lib\":\"%s\",\"case\":\"%s\",\"ms\":%.5f,\"objective\":%.10g,\"iterations\":%lld,\"evals\":%lld,\"ok\":%d,\"viol\":%.3g}\n",
              lib.c_str(), cs.c_str(), ms, obj, static_cast<long long>(it), static_cast<long long>(evals), ok ? 1 : 0, viol);
  std::fflush(stdout);
}

static std::string g_filter;
void solve_all(const std::string &cs, const optim::ConstrainedProblem &p, const Pack &x0, int reps, std::int64_t max_it) {
  for (auto alg : {optim::OptimaAlgorithm::SequentialQP, optim::OptimaAlgorithm::InternalProtocol, optim::OptimaAlgorithm::WorkingSet,
                   optim::OptimaAlgorithm::MeritMethod}) {
    if (!g_filter.empty() && cs.find(g_filter) == std::string::npos) return;
    optim::OptimaOptions o;
    o.algorithm = alg;
    o.sequential_qp.max_iterations = max_it;
    o.sequential_qp.constraint_tolerance = 1e-8;
    o.sequential_qp.optimality_tolerance = 1e-6;
    o.internal_protocol.max_iterations = max_it;
    o.internal_protocol.constraint_tolerance = 1e-8;
    o.internal_protocol.optimality_tolerance = 1e-6;
    o.working_set.max_iterations = max_it;
    try {
      optim::OptimaState r;
      std::vector<double> t;
      for (int k = 0; k <= reps; ++k) {
        const auto t0 = std::chrono::steady_clock::now();
        r = optim::optima(p, x0, o);
        const auto t1 = std::chrono::steady_clock::now();
        if (k > 0) t.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
      }
      std::sort(t.begin(), t.end());
      const double v = r.evaluation.value.item<double>();
      emit(alg_name(alg), cs, t[t.size() / 2], v, r.iteration, r.function_evaluations,
           r.exit_flag == optim::OptimaExitFlag::Converged, r.evaluation.max_constraint_violation);
    } catch (const pluss::Error &e) {
      std::cerr << cs << " " << alg_name(alg) << ": " << e.message() << "\n";
      emit(alg_name(alg), cs, 0.0, std::nan(""), 0, 0, false, std::nan(""));
    }
  }
}

} // namespace

int main(int argc, char **argv) {
  if (argc < 3) { std::cerr << "usage: optima_vs_fmincon_bench dump|run <dir>\n"; return 2; }
  const std::string mode = argv[1], dir = argv[2];
  if (argc > 3) g_filter = argv[3];
  if (mode == "dump") {
    dump_sv(dir, 300, 500, 20261221ULL);
    dump_sv(dir, 1000, 500, 20261222ULL);
    return 0;
  }

  // ---- Hock-Schittkowski style problems (same table as hs_parity.m) ------------------------------------------------
  {
    auto hs = [&](const char *name, optim::ConstrainedProblem p, const Pack &x0) { solve_all(name, p, x0, 3, 1000); };
    { optim::ConstrainedProblem p;
      p.objective.autodiff = [](const Pack &q) { return (1.0 - q.at("x1")).square(); };
      p.nonlinear.equality = [](const Pack &q) { return 10.0 * (q.at("x2") - q.at("x1").square()); };
      hs("hs_6", p, pk({{"x1", -1.2}, {"x2", 1}})); }
    { optim::ConstrainedProblem p;
      p.objective.autodiff = [](const Pack &q) { auto x1 = q.at("x1"), x2 = q.at("x2"); return 0.5 * x1 * x1 + x2 * x2 - x1 * x2 - 7.0 * x1 - 7.0 * x2; };
      p.nonlinear.inequality = [](const Pack &q) { return 4.0 * q.at("x1").square() + q.at("x2").square() - 25.0; };
      hs("hs_12", p, pk({{"x1", 0}, {"x2", 0}})); }
    { optim::ConstrainedProblem p;
      p.objective.autodiff = [](const Pack &q) { return 0.01 * q.at("x1").square() + q.at("x2").square() - 100.0; };
      p.nonlinear.inequality = [](const Pack &q) { return 10.0 - 10.0 * q.at("x1") + q.at("x2"); };
      p.bounds.lower = pk({{"x1", 2}, {"x2", -50}}); p.bounds.upper = pk({{"x1", 50}, {"x2", 50}});
      hs("hs_21", p, pk({{"x1", -1}, {"x2", -1}})); }
    { optim::ConstrainedProblem p;
      p.objective.autodiff = [](const Pack &q) { return (q.at("x1") - q.at("x2")).square() + (q.at("x2") - q.at("x3")).pow(4.0); };
      p.nonlinear.equality = [](const Pack &q) { return q.at("x1") * (1.0 + q.at("x2").square()) + q.at("x3").pow(4.0) - 3.0; };
      hs("hs_26", p, pk({{"x1", -2.6}, {"x2", 2}, {"x3", 2}})); }
    { optim::ConstrainedProblem p;
      p.objective.autodiff = [](const Pack &q) { auto x1 = q.at("x1"), x2 = q.at("x2"), x3 = q.at("x3"); return 9.0 - 8.0 * x1 - 6.0 * x2 - 4.0 * x3 + 2.0 * x1 * x1 + 2.0 * x2 * x2 + x3 * x3 + 2.0 * x1 * x2 + 2.0 * x1 * x3; };
      p.nonlinear.inequality = [](const Pack &q) { return q.at("x1") + q.at("x2") + 2.0 * q.at("x3") - 3.0; };
      p.bounds.lower = pk({{"x1", 0}, {"x2", 0}, {"x3", 0}});
      hs("hs_35", p, pk({{"x1", 0.5}, {"x2", 0.5}, {"x3", 0.5}})); }
    { optim::ConstrainedProblem p;
      p.objective.autodiff = [](const Pack &q) { auto x1 = q.at("x1"), x2 = q.at("x2"), x3 = q.at("x3"), x4 = q.at("x4"); return x1 * x4 * (x1 + x2 + x3) + x3; };
      p.nonlinear.inequality = [](const Pack &q) { return 25.0 - q.at("x1") * q.at("x2") * q.at("x3") * q.at("x4"); };
      p.nonlinear.equality = [](const Pack &q) { return q.at("x1").square() + q.at("x2").square() + q.at("x3").square() + q.at("x4").square() - 40.0; };
      p.bounds.lower = pk({{"x1", 1}, {"x2", 1}, {"x3", 1}, {"x4", 1}}); p.bounds.upper = pk({{"x1", 5}, {"x2", 5}, {"x3", 5}, {"x4", 5}});
      hs("hs_71", p, pk({{"x1", 1}, {"x2", 5}, {"x3", 5}, {"x4", 1}})); }
  }

  // ---- GARCH(1,1) on the files written by garch_dump -------------------------------------------------------------------
  for (const std::int64_t n : {40, 200, 800}) {
    const auto r = read_f64(dir + "/garch_" + std::to_string(n) + ".f64");
    double v0 = 0.0, m = 0.0;
    for (double x : r) m += x;
    m /= static_cast<double>(r.size());
    for (double x : r) v0 += (x - 0.0) * (x - 0.0);
    v0 /= static_cast<double>(r.size());
    (void)m;
    optim::ConstrainedProblem p;
    const Series rs = vec(r);
    const double v0c = v0;
    // sequential recursion in Series arithmetic so the tape gives the exact gradient
    p.objective.autodiff = [rs, n, v0c](const Pack &q) {
      const auto omega = q.at("omega"), alpha = q.at("alpha"), beta = q.at("beta");
      auto var = omega / (1.0 - alpha - beta).clamp(1e-8, 1e30);
      Series nll = sc(0.0).reshape({1});
      const auto rr = rs.host<double>();
      for (std::int64_t t = 0; t < n; ++t) {
        if (t > 0) var = omega + alpha * sc(rr[t - 1] * rr[t - 1]).reshape({1}) + beta * var;
        const auto vc = var.clamp(1e-12, 1e12);
        nll = nll + 0.5 * (vc.log() + sc(rr[t] * rr[t]).reshape({1}) / vc);
      }
      return nll.sum();
    };
    p.bounds.lower = pk({{"omega", 1e-8}, {"alpha", 0.0}, {"beta", 0.0}});
    p.bounds.upper = pk({{"omega", 1e30}, {"alpha", 1.0}, {"beta", 1.0}});
    p.linear.Aineq = mat({0.0, 1.0, 1.0}, 1, 3);
    p.linear.bineq = vec({0.999});
    solve_all("garch11_" + std::to_string(n), p, pk({{"omega", std::max(0.05 * v0, 1e-6)}, {"alpha", 0.15}, {"beta", 0.70}}), 3, 450);
    {
      // the same likelihood with forward-mode scalars: no tape, exact gradient from one pass
      optim::ConstrainedProblem pf = p;
      using F = optim::Fwd<3>;
      pf.objective.autodiff = {};
      pf.objective.analytic = optim::fwd_objective<3>([r](const std::array<F, 3> &q) {
        const F &omega = q[0], &alpha = q[1], &beta = q[2];
        F var = omega / (1.0 - alpha - beta);
        if (var.v < 1e-12 || var.v > 1e12 || !std::isfinite(var.v)) var = F(1e-12);
        F nll(0.0);
        for (std::size_t t = 0; t < r.size(); ++t) {
          if (t > 0) var = omega + alpha * (r[t - 1] * r[t - 1]) + beta * var;
          F vc = var;
          if (vc.v < 1e-12) vc = F(1e-12); else if (vc.v > 1e12) vc = F(1e12);
          nll = nll + 0.5 * (optim::log(vc) + (r[t] * r[t]) / vc);
        }
        return nll;
      });
      solve_all("garch11_" + std::to_string(n) + "_fwd", pf, pk({{"omega", std::max(0.05 * v0, 1e-6)}, {"alpha", 0.15}, {"beta", 0.70}}), 3, 450);
    }
  }

  // ---- stochastic volatility: Kalman quasi-likelihood and particle filter ----------------------------------------------
  for (const std::int64_t T : {300, 1000}) {
    SvData d;
    d.T = T; d.N = 500;
    const std::string tag = std::to_string(T);
    d.r = read_f64(dir + "/sv_r_" + tag + ".f64");
    d.eps = read_f64(dir + "/sv_eps_" + tag + ".f64");
    d.u = read_f64(dir + "/sv_u_" + tag + ".f64");
    {
      optim::ConstrainedProblem p;
      using F = optim::Fwd<3>;
      const auto rr = d.r;
      p.objective.analytic = optim::fwd_objective<3>([rr](const std::array<F, 3> &q) {
        const F &mu = q[0], &phi = q[1], &sigma = q[2];
        const double m = -1.2703628454614782, R = kPi * kPi / 2.0;
        F a = mu, P = (sigma * sigma) / (1.0 - phi * phi), nll(0.0);
        for (double rt : rr) {
          const double y = std::log(rt * rt + 1e-12);
          const F Fv = P + R, v = (-1.0) * (a + m) + y;
          nll = nll + 0.5 * (optim::log(Fv * (2.0 * kPi)) + (v * v) / Fv);
          const F K = P / Fv, af = a + K * v, Pf = P * (1.0 - K);
          a = mu + phi * (af - mu);
          P = phi * phi * Pf + sigma * sigma;
        }
        return nll;
      });
      p.bounds.lower = pk({{"mu", -10}, {"phi", -0.99}, {"sigma", 0.01}});
      p.bounds.upper = pk({{"mu", 10}, {"phi", 0.995}, {"sigma", 2.0}});
      solve_all("sv_qml_" + tag + "_fwd", p, pk({{"mu", 0.0}, {"phi", 0.5}, {"sigma", 0.5}}), 3, 200);
    }
    {
      // the quasi-likelihood written as a plain Series recursion: optima differentiates it with its tape
      auto p = optim::ConstrainedProblem{};
      const auto rr = d.r;
      p.objective.autodiff = [rr](const Pack &q) {
        const auto mu = q.at("mu"), phi = q.at("phi"), sigma = q.at("sigma");
        const double m = -1.2703628454614782, R = kPi * kPi / 2.0;
        Series a = mu, P = (sigma * sigma) / (1.0 - phi * phi), nll = sc(0.0).reshape({1});
        for (double rt : rr) {
          const double y = std::log(rt * rt + 1e-12);
          const Series F = P + R, v = (a + m) * (-1.0) + y;
          nll = nll + 0.5 * ((F * (2.0 * kPi)).log() + v * v / F);
          const Series K = P / F, af = a + K * v, Pf = P * (1.0 - K);
          a = mu + phi * (af - mu);
          P = phi * phi * Pf + sigma * sigma;
        }
        return nll.sum();
      };
      p.bounds.lower = pk({{"mu", -10}, {"phi", -0.99}, {"sigma", 0.01}});
      p.bounds.upper = pk({{"mu", 10}, {"phi", 0.995}, {"sigma", 2.0}});
      solve_all("sv_qml_" + tag, p, pk({{"mu", 0.0}, {"phi", 0.5}, {"sigma", 0.5}}), 1, 200);
    }
    {
      // the particle filter written as plain Series operations (the resampling indices are read from the weights);
      // optima differentiates it with its tape, with no gradient supplied
      auto p = optim::ConstrainedProblem{};
      std::vector<Series> eps_rows;
      for (std::int64_t t = 0; t < T; ++t)
        eps_rows.push_back(vec(std::vector<double>(d.eps.begin() + t * d.N, d.eps.begin() + (t + 1) * d.N)));
      const Series eps0 = vec(std::vector<double>(d.eps.begin(), d.eps.begin() + d.N));
      const auto rr = d.r, uu = d.u;
      const std::int64_t N = d.N;
      p.objective.autodiff = [=](const Pack &q) {
        const auto mu = q.at("mu"), phi = q.at("phi"), sigma = q.at("sigma");
        Series h = mu + sigma / (1.0 - phi * phi).sqrt() * eps0;
        Series ll = sc(0.0);
        for (std::int64_t t = 0; t < T; ++t) {
          h = mu + phi * (h - mu) + sigma * eps_rows[static_cast<std::size_t>(t)];
          const Series w = (h * (-0.5) - (h * (-1.0)).exp() * (0.5 * rr[static_cast<std::size_t>(t)] * rr[static_cast<std::size_t>(t)])).exp() * (1.0 / std::sqrt(2.0 * kPi));
          const Series sumw = w.sum();
          ll = ll + (sumw / static_cast<double>(N)).clamp(1e-300, 1e300).log();
          const auto wh = w.host<double>();
          double tot = 0.0;
          for (double x : wh) tot += x;
          std::vector<std::int64_t> idx(static_cast<std::size_t>(N));
          double cum = wh[0] / tot;
          const double pos = uu[static_cast<std::size_t>(t)] / static_cast<double>(N);
          std::int64_t j = 0;
          for (std::int64_t i = 0; i < N; ++i) {
            const double target = pos + static_cast<double>(i) / static_cast<double>(N);
            while (target > cum && j < N - 1) { ++j; cum += wh[static_cast<std::size_t>(j)] / tot; }
            idx[static_cast<std::size_t>(i)] = j;
          }
          h = h.index_select(0, pluss::make_series(idx, {N}).to(pluss::ScalarType::Int64));
        }
        return (ll * (-1.0)).reshape({1}).sum();
      };
      p.bounds.lower = pk({{"mu", -10}, {"phi", -0.99}, {"sigma", 0.01}});
      p.bounds.upper = pk({{"mu", 10}, {"phi", 0.995}, {"sigma", 2.0}});
      solve_all("sv_pf_" + tag, p, pk({{"mu", 0.0}, {"phi", 0.5}, {"sigma", 0.5}}), 1, 200);
    }
  }
  return 0;
}
