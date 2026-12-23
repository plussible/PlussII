// Biology benchmark: runs the pluss side of natsci_biology_vs_scipy.py.
// Writes inputs, results and timings to a work folder; the Python side recomputes every result independently and compares.
#include <pluss/ma.h>
#include <pluss/tils/kit/parallel.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <numbers>
#include <random>
#include <string>
#include <vector>

namespace growth = pluss::subsp::natsci::biology::population::growth;
namespace delay = pluss::subsp::natsci::biology::population::delay;
namespace ef = pluss::subsp::natsci::biology::systems::enzyme_fitting;
namespace enz = pluss::subsp::natsci::biology::systems::enzymes;
namespace met = pluss::subsp::natsci::biology::metabolism;
using pluss::ScalarType;
using pluss::Series;

namespace {
using Clock = std::chrono::steady_clock;
std::string work;
std::ofstream times_file;
const auto f64 = ScalarType::Float64;

std::vector<double> flat(const Series &s) { return s.reshape({s.numel()}).items<double>(); }
Series vec(const std::vector<double> &v, std::vector<std::int64_t> shape = {}) {
  return (shape.empty() ? pluss::series::make(v) : pluss::series::make(v, shape)).to(f64);
}
void dump(const std::string &name, const std::vector<double> &v) {
  std::ofstream f(work + "/" + name + ".bin", std::ios::binary);
  f.write(reinterpret_cast<const char *>(v.data()), static_cast<std::streamsize>(v.size() * sizeof(double)));
}
template <class Fn> double median_ms(Fn &&fn, int rounds = 7) {
  fn();
  std::vector<double> t;
  for (int i = 0; i < rounds; ++i) {
    const auto a = Clock::now();
    fn();
    t.push_back(std::chrono::duration<double, std::milli>(Clock::now() - a).count());
  }
  std::sort(t.begin(), t.end());
  return t[t.size() / 2];
}
void record(const std::string &name, double ms) { times_file << name << " " << ms << "\n"; }
std::mt19937_64 rng(20261223);
std::vector<double> uniform(std::int64_t n, double lo, double hi) {
  std::uniform_real_distribution<double> d(lo, hi);
  std::vector<double> v(static_cast<std::size_t>(n));
  for (auto &x : v) x = d(rng);
  return v;
}
} // namespace

int main(int argc, char **argv) {
  work = argc > 1 ? argv[1] : "/tmp/natsci_biology";
  std::string cmd = "mkdir -p " + work;
  if (std::system(cmd.c_str()) != 0) return 1;
  times_file.open(work + "/pluss_times.txt");

  // ---- logistic and Gompertz growth, 1e6 times
  {
    const std::int64_t n = 1000000;
    const auto t = uniform(n, 0.0, 20.0), n0 = uniform(n, 0.1, 5.0);
    dump("gr_t", t); dump("gr_n0", n0);
    const auto ts = vec(t), n0s = vec(n0);
    dump("gr_logistic", flat(growth::logistic(n0s, 0.7, 10.0, ts)));
    dump("gr_gompertz", flat(growth::gompertz(n0s, 0.7, 10.0, ts)));
    record("logistic_1e6", median_ms([&] { (void)growth::logistic(n0s, 0.7, 10.0, ts); }));
    record("gompertz_1e6", median_ms([&] { (void)growth::gompertz(n0s, 0.7, 10.0, ts); }));
  }
  // ---- delayed growth: the rightmost root of lambda + a + b exp(-lambda tau) = 0 for 1e5 coefficient triples; the critical delay of Hutchinson's equation
  {
    const std::int64_t n = 100000;
    const auto a = uniform(n, -0.5, 1.0), b = uniform(n, 0.1, 2.0), tau = uniform(n, 0.2, 3.0);
    dump("dl_a", a); dump("dl_b", b); dump("dl_tau", tau);
    const auto as = vec(a), bs = vec(b), taus = vec(tau);
    const auto root = delay::rightmost_root(as, bs, taus);
    dump("dl_re", flat(root.re)); dump("dl_im", flat(root.im));
    record("rightmost_root_1e5", median_ms([&] { (void)delay::rightmost_root(as, bs, taus); }));
    std::vector<double> rs{0.1, 0.5, 1.0, 2.0, 7.0}, crit;
    for (const double r : rs) crit.push_back(delay::hutchinson_critical_delay(r));
    dump("dl_r", rs); dump("dl_crit", crit);
  }
  // ---- progress-curve fit of an enzyme: 4 starting concentrations x 10 times, noise 0.02, Vmax = 2, Km = 5
  {
    const auto initial = vec({2.0, 5.0, 10.0, 20.0});
    const auto times = pluss::series::arange(1, 11, 1, f64).mul(0.5);
    const auto clean = enz::integrated_michaelis_menten(times.unsqueeze(0), initial.unsqueeze(-1), 2.0, 5.0);
    const auto noisy = clean.add(pluss::series::randn({4, 10}, f64, 11).mul(0.02));
    dump("en_t", flat(times)); dump("en_s", flat(noisy)); dump("en_s0", flat(initial)); dump("en_clean", flat(clean));
    const ef::ProgressData data{.times = times, .substrate = noisy, .initial = initial};
    const auto guess = ef::initial_guess(data);
    dump("en_guess", flat(guess));
    const auto fit = ef::fit_integrated(data, guess);
    dump("en_beta", flat(fit.fit.beta)); dump("en_se", flat(fit.intervals.standard_error));
    record("fit_integrated_4x10", median_ms([&] { (void)ef::fit_integrated(data, guess); }));
  }
  // ---- flux balance of a random network, 40 metabolites x 80 reactions, 20 networks
  {
    const std::int64_t m = 40, r = 80, count = 20;
    std::vector<std::vector<double>> stoich_all, lo_all, hi_all, c_all;
    std::vector<double> objective, status;
    std::vector<met::Network> nets;
    std::vector<Series> objs;
    for (std::int64_t k = 0; k < count; ++k) {
      std::vector<double> S(static_cast<std::size_t>(m * r), 0.0);
      std::uniform_real_distribution<double> u(-1.0, 1.0), p(0.0, 1.0);
      for (auto &x : S) x = p(rng) < 0.12 ? std::round(u(rng) * 3.0) : 0.0;
      const auto hi = uniform(r, 1.0, 10.0);
      std::vector<double> lo(static_cast<std::size_t>(r), 0.0), v0(static_cast<std::size_t>(r));
      for (std::int64_t j = 0; j < r; ++j) v0[static_cast<std::size_t>(j)] = hi[static_cast<std::size_t>(j)] * p(rng);
      v0.back() = hi.back() * 0.5 + 0.01;
      for (std::int64_t i = 0; i < m; ++i) {   // the last column balances the others at the flux v0, so the network is feasible
        double sum = 0.0;
        for (std::int64_t j = 0; j + 1 < r; ++j) sum += S[static_cast<std::size_t>(i * r + j)] * v0[static_cast<std::size_t>(j)];
        S[static_cast<std::size_t>(i * r + r - 1)] = -sum / v0.back();
      }
      std::vector<double> c(static_cast<std::size_t>(r), 0.0);
      for (auto &x : c) x = u(rng);
      stoich_all.push_back(S); lo_all.push_back(lo); hi_all.push_back(hi); c_all.push_back(c);
      nets.push_back(met::Network{.stoichiometry = vec(S, {m, r}), .lower = vec(lo), .upper = vec(hi)});
      objs.push_back(vec(c));
    }
    std::vector<double> all;
    for (std::int64_t k = 0; k < count; ++k) {
      all.insert(all.end(), stoich_all[static_cast<std::size_t>(k)].begin(), stoich_all[static_cast<std::size_t>(k)].end());
      all.insert(all.end(), hi_all[static_cast<std::size_t>(k)].begin(), hi_all[static_cast<std::size_t>(k)].end());
      all.insert(all.end(), c_all[static_cast<std::size_t>(k)].begin(), c_all[static_cast<std::size_t>(k)].end());
      const auto s = met::flux_balance(nets[static_cast<std::size_t>(k)], objs[static_cast<std::size_t>(k)]);
      objective.push_back(s.objective.item<double>());
      status.push_back(s.status.item<double>());
    }
    dump("fb_all", all); dump("fb_objective", objective); dump("fb_status", status);
    record("flux_balance_20x40x80", median_ms([&] { for (std::int64_t k = 0; k < count; ++k) (void)met::flux_balance(nets[static_cast<std::size_t>(k)], objs[static_cast<std::size_t>(k)]); }, 3));
    // the same twenty networks with one network on each core (parfor): independent LPs, no shared state
    record("flux_balance_20x40x80_parfor", median_ms([&] {
      (void)pluss::tils::parfor(count, [&](std::int64_t k) {
        return met::flux_balance(nets[static_cast<std::size_t>(k)], objs[static_cast<std::size_t>(k)]).objective.item<double>();
      });
    }, 3));
  }
  return 0;
}
