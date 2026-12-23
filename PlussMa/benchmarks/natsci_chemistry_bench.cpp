// Chemistry benchmark: runs the pluss side of natsci_chemistry_vs_scipy.py.
// Writes inputs, results and timings to a work folder; the Python side recomputes every result independently and compares.
#include <pluss/ma.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <numbers>
#include <random>
#include <string>
#include <vector>

namespace chemistry = pluss::subsp::natsci::chemistry;
namespace cr = chemistry::crystallization;
namespace rt = chemistry::rate_theory;
namespace surface = chemistry::surface;
namespace polymers = chemistry::polymers;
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
std::vector<double> normal(std::int64_t n, double sigma) {
  std::normal_distribution<double> d(0.0, sigma);
  std::vector<double> v(static_cast<std::size_t>(n));
  for (auto &x : v) x = d(rng);
  return v;
}
} // namespace

int main(int argc, char **argv) {
  work = argc > 1 ? argv[1] : "/tmp/natsci_chemistry";
  std::string cmd = "mkdir -p " + work;
  if (std::system(cmd.c_str()) != 0) return 1;
  times_file.open(work + "/pluss_times.txt");

  // ---- JMAK transformed fraction, 1e6 times, k = 2e-3 and n = 3
  {
    const auto t = uniform(1000000, 0.5, 15.0);
    dump("jm_t", t);
    const auto ts = vec(t);
    dump("jm_x", flat(cr::jmak_fraction(ts, 2e-3, 3.0)));
    record("jmak_1e6", median_ms([&] { (void)cr::jmak_fraction(ts, 2e-3, 3.0); }));
  }
  // ---- Avrami fit: 1e4 curves of 20 noisy points, the exponent from 1.5 to 4 and the constant 1e-4 to 1e-2
  {
    const std::int64_t curves = 10000, points = 20;
    const auto n = uniform(curves, 1.5, 4.0), k = uniform(curves, 1e-4, 1e-2);
    std::vector<double> t(static_cast<std::size_t>(curves * points)), x(t.size());
    const auto noise = normal(curves * points, 0.01);
    for (std::int64_t c = 0; c < curves; ++c) {
      // times spread over the part of the curve where the fraction is between 0.05 and 0.95
      const double t05 = std::pow(-std::log(0.95) / k[static_cast<std::size_t>(c)], 1.0 / n[static_cast<std::size_t>(c)]);
      const double t95 = std::pow(-std::log(0.05) / k[static_cast<std::size_t>(c)], 1.0 / n[static_cast<std::size_t>(c)]);
      for (std::int64_t p = 0; p < points; ++p) {
        const double tt = t05 + (t95 - t05) * (static_cast<double>(p) / (points - 1));
        const auto i = static_cast<std::size_t>(c * points + p);
        t[i] = tt;
        x[i] = std::clamp(1.0 - std::exp(-k[static_cast<std::size_t>(c)] * std::pow(tt, n[static_cast<std::size_t>(c)])) + noise[i], 0.02, 0.98);
      }
    }
    dump("av_t", t); dump("av_x", x);
    const auto ts = vec(t, {curves, points}), xs = vec(x, {curves, points});
    const auto fit = cr::avrami_fit(ts, xs);
    dump("av_n", flat(fit.exponent)); dump("av_k", flat(fit.rate));
    record("avrami_fit_1e4x20", median_ms([&] { (void)cr::avrami_fit(ts, xs); }));
  }
  // ---- Eyring: rate constants for 1e6 free energies and temperatures; one fit of 200 noisy rate constants
  {
    const auto dg = uniform(1000000, 40000.0, 120000.0), temp = uniform(1000000, 250.0, 450.0);
    dump("ey_dg", dg); dump("ey_t", temp);
    const auto dgs = vec(dg), ts = vec(temp);
    dump("ey_k", flat(rt::eyring_rate(dgs, ts)));
    record("eyring_rate_1e6", median_ms([&] { (void)rt::eyring_rate(dgs, ts); }));
    const std::int64_t m = 200;
    const auto tt = uniform(m, 280.0, 360.0), noise = normal(m, 0.02);
    std::vector<double> kk(static_cast<std::size_t>(m));
    for (std::int64_t i = 0; i < m; ++i) {
      const double T = tt[static_cast<std::size_t>(i)];
      kk[static_cast<std::size_t>(i)] = std::exp(std::log(1.380649e-23 * T / 6.62607015e-34) - (62000.0 - 30.0 * T) / (8.314462618 * T) + noise[static_cast<std::size_t>(i)]);
    }
    dump("ef_t", tt); dump("ef_k", kk);
    const auto fit = rt::eyring_fit(vec(tt), vec(kk));
    dump("ef_out", {fit.enthalpy.item<double>(), fit.entropy.item<double>(), fit.enthalpy_error.item<double>(), fit.entropy_error.item<double>()});
    const auto ts2 = vec(tt), ks2 = vec(kk);
    record("eyring_fit_200", median_ms([&] { (void)rt::eyring_fit(ts2, ks2); }));
  }
  // ---- Flory-Huggins binodal: 1e4 symmetric mixtures; 2000 mixtures of chains of different length
  {
    const std::int64_t n = 10000;
    const auto chi = uniform(n, 2.1, 4.5);
    dump("fh_chi", chi);
    const auto chis = vec(chi), one = pluss::series::ones({n}, f64);
    const auto b = polymers::fh_binodal(chis, one, one);
    dump("fh_low", flat(b.low)); dump("fh_high", flat(b.high));
    record("fh_binodal_1e4", median_ms([&] { (void)polymers::fh_binodal(chis, one, one); }, 3));
    const std::int64_t q = 2000;
    const auto n1 = uniform(q, 1.0, 20.0), n2 = uniform(q, 1.0, 20.0), factor = uniform(q, 1.2, 3.0);
    std::vector<double> chi2(static_cast<std::size_t>(q));
    for (std::int64_t i = 0; i < q; ++i) {
      const double a = n1[static_cast<std::size_t>(i)], c = n2[static_cast<std::size_t>(i)];
      chi2[static_cast<std::size_t>(i)] = 0.5 * std::pow(1.0 / std::sqrt(a) + 1.0 / std::sqrt(c), 2.0) * factor[static_cast<std::size_t>(i)];
    }
    dump("fg_n1", n1); dump("fg_n2", n2); dump("fg_chi", chi2);
    const auto g = polymers::fh_binodal(vec(chi2), vec(n1), vec(n2));
    dump("fg_low", flat(g.low)); dump("fg_high", flat(g.high));
    const auto c2 = vec(chi2), a1 = vec(n1), a2 = vec(n2);
    record("fh_binodal_2000_unequal", median_ms([&] { (void)polymers::fh_binodal(c2, a1, a2); }, 3));
  }
  // ---- surface: Langmuir and BET isotherms at 1e6 points; the BET fit of 1e4 noisy isotherms of 8 points
  {
    const std::int64_t n = 1000000;
    const auto p = uniform(n, 0.0, 100.0), x = uniform(n, 0.01, 0.9), c = uniform(n, 5.0, 300.0);
    dump("su_p", p); dump("su_x", x); dump("su_c", c);
    const auto ps = vec(p), xs = vec(x), cs = vec(c);
    dump("su_langmuir", flat(surface::langmuir(ps, 2.0)));
    dump("su_bet", flat(surface::bet(xs, cs)));
    record("langmuir_1e6", median_ms([&] { (void)surface::langmuir(ps, 2.0); }));
    record("bet_1e6", median_ms([&] { (void)surface::bet(xs, cs); }));
    const std::int64_t curves = 10000, points = 8;
    const auto qm = uniform(curves, 0.5, 5.0), cc = uniform(curves, 20.0, 200.0), noise = normal(curves * points, 0.002);
    std::vector<double> xx(static_cast<std::size_t>(curves * points)), qq(xx.size());
    for (std::int64_t i = 0; i < curves; ++i)
      for (std::int64_t j = 0; j < points; ++j) {
        const double xv = 0.06 + 0.04 * static_cast<double>(j);
        const double cv = cc[static_cast<std::size_t>(i)];
        const auto idx = static_cast<std::size_t>(i * points + j);
        xx[idx] = xv;
        qq[idx] = qm[static_cast<std::size_t>(i)] * cv * xv / ((1.0 - xv) * (1.0 - xv + cv * xv)) * (1.0 + noise[idx]);
      }
    dump("bf_x", xx); dump("bf_q", qq);
    const auto xb = vec(xx, {curves, points}), qb = vec(qq, {curves, points});
    const auto fit = surface::bet_fit(xb, qb);
    dump("bf_qm", flat(fit.monolayer)); dump("bf_c", flat(fit.c)); dump("bf_r2", flat(fit.r_squared));
    record("bet_fit_1e4x8", median_ms([&] { (void)surface::bet_fit(xb, qb); }));
  }
  return 0;
}
