// Physics (thermodynamics and orbits) benchmark: runs the pluss side of natsci_physics_vs_numpy.py.
// Writes inputs, results and timings to a work folder; the Python side recomputes every result independently and compares.
// Run through the Python driver:  python3 PlussMa/benchmarks/natsci_physics_vs_numpy.py
#include <pluss/ma.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <numbers>
#include <random>
#include <string>
#include <vector>

namespace common = pluss::subsp::natsci::common;
namespace thermo = pluss::subsp::natsci::physics::thermo;
namespace astro = pluss::subsp::natsci::physics::astro;
using pluss::ScalarType;
using pluss::Series;
using common::ScalarQuantity;
using common::SeriesQuantity;

namespace {
using Clock = std::chrono::steady_clock;
std::string work;
std::ofstream times_file;

std::vector<double> flat(const Series &s) { return s.reshape({s.numel()}).items<double>(); }
Series vec(const std::vector<double> &v, std::vector<std::int64_t> shape = {}) {
  return (shape.empty() ? pluss::series::make(v) : pluss::series::make(v, shape)).to(ScalarType::Float64);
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
std::mt19937_64 rng(20261222);
std::vector<double> uniform(std::int64_t n, double lo, double hi) {
  std::uniform_real_distribution<double> d(lo, hi);
  std::vector<double> v(static_cast<std::size_t>(n));
  for (auto &x : v) x = d(rng);
  return v;
}
void report(const std::string &name, double ms) { times_file << name << " " << ms << "\n"; }
} // namespace

int main(int argc, char **argv) {
  if (argc < 2) { std::cerr << "usage: natsci_physics_bench <work folder>\n"; return 2; }
  work = argv[1];
  times_file.open(work + "/pluss_times.txt");
  const auto mu = ScalarQuantity<astro::GravParam>::from_si(3.986004418e14);

  // 1. ideal gas pressure, 1e6 states
  {
    const std::int64_t n = 1000000;
    const auto na = uniform(n, 0.5, 5.0), te = uniform(n, 200.0, 1500.0), vo = uniform(n, 0.01, 0.5);
    const auto amount = SeriesQuantity<common::Amount>::from_si(vec(na));
    const auto temperature = common::TemperaturePoint<Series>::from_si(vec(te));
    const auto volume = SeriesQuantity<common::Volume>::from_si(vec(vo));
    Series p = pluss::series::undefined();
    report("ideal_gas_pressure", median_ms([&] { p = thermo::pressure(amount, temperature, volume).si_value(); }));
    dump("ig_n", na); dump("ig_t", te); dump("ig_v", vo); dump("ig_p", flat(p));
  }
  // 2. NASA seven-coefficient properties of nitrogen, 1e6 temperatures
  {
    thermo::SpeciesData n2;
    n2.name = "N2"; n2.composition = {{"N", 2.0}}; n2.molar_mass = 0.0280134; n2.t_min = 300.0; n2.t_mid = 1000.0; n2.t_max = 5000.0;
    n2.low = {3.29867700, 1.40824040e-3, -3.96322200e-6, 5.64151500e-9, -2.44485400e-12, -1.02089990e3, 3.95037200};
    n2.high = {2.92664000, 1.48797680e-3, -5.68476000e-7, 1.00970380e-10, -6.75335100e-15, -9.22797700e2, 5.98052800};
    const thermo::Nasa7 model({n2}, vec({300.0}));
    const std::int64_t n = 1000000;
    const auto te = uniform(n, 300.0, 4500.0);
    const auto temperature = common::TemperaturePoint<Series>::from_si(vec(te));
    thermo::MolarProps p = thermo::props(model, temperature);
    report("nasa_props", median_ms([&] { p = thermo::props(model, temperature); }));
    dump("nasa_t", te); dump("nasa_cp", flat(p.cp.si_value())); dump("nasa_h", flat(p.h.si_value()));
    dump("nasa_s", flat(p.s.si_value())); dump("nasa_g", flat(p.g.si_value()));
  }
  // 3. Kepler's equation, 1e6 (e, M)
  {
    const std::int64_t n = 1000000;
    const auto e = uniform(n, 0.0, 0.95), m = uniform(n, 0.0, 2.0 * std::numbers::pi);
    const Series es = vec(e), ms = vec(m);
    Series big_e = pluss::series::undefined();
    report("kepler_solve", median_ms([&] { big_e = astro::solve_mean(es, ms).anomaly; }));
    dump("kep_e", e); dump("kep_m", m); dump("kep_anomaly", flat(big_e));
  }
  // 4. state <-> elements, 1e5 orbits away from the singular cases
  {
    const std::int64_t n = 100000;
    const auto a = uniform(n, 6.8e6, 4.5e7), e = uniform(n, 0.05, 0.9), inc = uniform(n, 0.1, 3.0), node = uniform(n, 0.0, 6.2),
               peri = uniform(n, 0.1, 6.2), nu = uniform(n, 0.0, 6.2);
    const auto dim = [](const std::vector<double> &v) { return SeriesQuantity<common::Dimensionless>::from_si(vec(v)); };
    const auto el = astro::make_elem(SeriesQuantity<common::Length>::from_si(vec(a)), dim(e), dim(inc), dim(node), dim(peri), dim(nu));
    astro::OrbitState st = astro::from_elem(el, mu);
    report("from_elem", median_ms([&] { st = astro::from_elem(el, mu); }));
    astro::Elements back = astro::to_elem(st, mu);
    report("to_elem", median_ms([&] { back = astro::to_elem(st, mu); }));
    dump("oe_a", a); dump("oe_e", e); dump("oe_i", inc); dump("oe_node", node); dump("oe_peri", peri); dump("oe_nu", nu);
    dump("oe_r", flat(st.position().si_value())); dump("oe_v", flat(st.velocity().si_value()));
    dump("oe_back_a", flat(back.axis().si_value())); dump("oe_back_e", flat(back.ecc().si_value())); dump("oe_back_i", flat(back.tilt().si_value()));
    dump("oe_back_node", flat(back.node().si_value())); dump("oe_back_peri", flat(back.peri().si_value())); dump("oe_back_nu", flat(back.phase().si_value()));
  }
  // 5. propagation of states, 500 orbits (the reference integrates every orbit numerically)
  {
    const std::int64_t n = 500;
    const auto a = uniform(n, 7.0e6, 3.0e7), e = uniform(n, 0.0, 0.7), inc = uniform(n, 0.1, 3.0), node = uniform(n, 0.0, 6.2),
               peri = uniform(n, 0.1, 6.2), nu = uniform(n, 0.0, 6.2), t = uniform(n, 1000.0, 20000.0);
    const auto dim = [](const std::vector<double> &v) { return SeriesQuantity<common::Dimensionless>::from_si(vec(v)); };
    const auto st = astro::from_elem(astro::make_elem(SeriesQuantity<common::Length>::from_si(vec(a)), dim(e), dim(inc), dim(node), dim(peri), dim(nu)), mu);
    const auto elapsed = SeriesQuantity<common::Time>::from_si(vec(t));
    astro::StatePropResult r = astro::advance(st, elapsed, mu);
    report("advance_state_500", median_ms([&] { r = astro::advance(st, elapsed, mu); }));
    dump("adv_r0", flat(st.position().si_value())); dump("adv_v0", flat(st.velocity().si_value())); dump("adv_t", t);
    dump("adv_r1", flat(r.state.position().si_value())); dump("adv_v1", flat(r.state.velocity().si_value()));
  }
  // 6. Lambert transfers, 1e5 (verified by flying each departure state to its target)
  {
    const std::int64_t n = 100000;
    const auto ra = uniform(n, 7.0e6, 4.0e7), rb = uniform(n, 7.0e6, 4.0e7), th = uniform(n, 0.3, 2.8), ph = uniform(n, -0.6, 0.6), t = uniform(n, 3000.0, 30000.0);
    std::vector<double> r1(static_cast<std::size_t>(n) * 3), r2(static_cast<std::size_t>(n) * 3);
    for (std::int64_t i = 0; i < n; ++i) {
      r1[3 * i] = ra[i]; r1[3 * i + 1] = 0.0; r1[3 * i + 2] = 0.0;
      r2[3 * i] = rb[i] * std::cos(th[i]) * std::cos(ph[i]); r2[3 * i + 1] = rb[i] * std::sin(th[i]) * std::cos(ph[i]); r2[3 * i + 2] = rb[i] * std::sin(ph[i]);
    }
    astro::LambertOptions opt;
    opt.strict = false;
    const auto p1 = SeriesQuantity<common::Length>::from_si(vec(r1, {n, 3})), p2 = SeriesQuantity<common::Length>::from_si(vec(r2, {n, 3}));
    const auto flight = SeriesQuantity<common::Time>::from_si(vec(t));
    astro::LambertResult l = astro::lambert(p1, p2, flight, mu, opt);
    report("lambert_1e5", median_ms([&] { l = astro::lambert(p1, p2, flight, mu, opt); }, 5));
    astro::KeplerOptions ko;
    ko.strict = false;
    const auto flown = astro::advance(astro::make_state(p1, l.depart), flight, mu, ko);
    dump("lam_r1", r1); dump("lam_r2", r2); dump("lam_t", t);
    dump("lam_v1", flat(l.depart.si_value())); dump("lam_v2", flat(l.arrive.si_value()));
    dump("lam_conv", flat(l.converged.to(ScalarType::Float64)));
    dump("lam_flown_conv", flat(flown.converged.to(ScalarType::Float64))); dump("lam_flown_r", flat(flown.state.position().si_value())); dump("lam_flown_v", flat(flown.state.velocity().si_value()));
  }
  std::cout << "ok\n";
}
