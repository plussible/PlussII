// Mechanics and quantum benchmark: runs the pluss side of natsci_mechanics_quantum_vs_numpy.py.
// Writes inputs, results and timings to a work folder; the Python side recomputes every result independently and compares.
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
namespace mechanics = pluss::subsp::natsci::physics::mechanics;
namespace quantum = pluss::subsp::natsci::physics::quantum;
using pluss::ScalarType;
using pluss::Series;
using common::ScalarQuantity;
using common::SeriesQuantity;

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
void dump_complex(const std::string &name, const Series &z) {
  dump(name + "_re", flat(z.real()));
  dump(name + "_im", flat(z.imag()));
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
Series cplx(const Series &re, const Series &im) { return pluss::series::complex(re, im); }
} // namespace

int main(int argc, char **argv) {
  work = argc > 1 ? argv[1] : "/tmp/natsci_mq";
  std::string cmd = "mkdir -p " + work;
  if (std::system(cmd.c_str()) != 0) return 1;
  times_file.open(work + "/pluss_times.txt");
  const auto mass = [](const Series &s) { return SeriesQuantity<common::Mass>::from_si(s); };
  const auto length = [](const Series &s) { return SeriesQuantity<common::Length>::from_si(s); };
  const auto speed = [](const Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto G = ScalarQuantity<common::GravitationalConstant>::from_si(1.0);

  // ---- mechanics: N-body gravity and energy, G = 1, softening 0.05
  {
    const std::int64_t n = 1500;
    const double eps = 0.05;
    const auto m = uniform(n, 0.5, 2.0), x = uniform(3 * n, -1.0, 1.0), v = uniform(3 * n, -0.5, 0.5);
    dump("nb_m", m); dump("nb_x", x); dump("nb_v", v);
    const auto bodies = mechanics::make(mass(vec(m)), length(vec(x, {n, 3})), speed(vec(v, {n, 3})));
    const auto soft = ScalarQuantity<common::Length>::from_si(eps);
    dump("nb_acc", flat(mechanics::gravity(bodies, G, soft).si_value()));
    dump("nb_energy", {flat(mechanics::total_energy(bodies, G, soft).si_value())[0], flat(mechanics::total_kinetic(bodies).si_value())[0], flat(mechanics::potential_energy(bodies, G, soft).si_value())[0]});
    record("gravity_1500", median_ms([&] { (void)mechanics::gravity(bodies, G, soft); }));
    record("energy_1500", median_ms([&] { (void)mechanics::total_energy(bodies, G, soft); }));
  }
  // ---- mechanics: leapfrog on an eccentric two-body orbit (equal masses, e = 0.6), 8000 steps over one period
  {
    const double e = 0.6, a = 1.0;                       // semi-major axis of the relative orbit; total mass 2, G = 1
    const double mu = 2.0, period = 2.0 * std::numbers::pi * std::sqrt(a * a * a / mu);
    const double rp = a * (1.0 - e), vp = std::sqrt(mu * (1.0 + e) / (a * (1.0 - e)));
    // relative orbit at periapsis on the x axis, velocity along y; the centre of mass at rest at the origin
    const auto start = [&] {
      return mechanics::make(mass(vec({1.0, 1.0})), length(vec({-0.5 * rp, 0.0, 0.0, 0.5 * rp, 0.0, 0.0}, {2, 3})), speed(vec({0.0, -0.5 * vp, 0.0, 0.0, 0.5 * vp, 0.0}, {2, 3})));
    };
    dump("lf_setup", {e, a, mu, period, rp, vp});
    const std::int64_t steps = 8000;
    const auto step = ScalarQuantity<common::Time>::from_si(period / static_cast<double>(steps));
    const auto accel = [&](const mechanics::Bodies &b) { return mechanics::gravity(b, G); };
    const auto run = [&] {
      auto b = start();
      for (std::int64_t k = 0; k < steps; ++k) b = mechanics::leapfrog(b, step, accel);
      return b;
    };
    const auto end = run();
    dump("lf_pos", flat(end.position().si_value()));
    dump("lf_vel", flat(end.velocity().si_value()));
    dump("lf_energy", {flat(mechanics::total_energy(start(), G).si_value())[0], flat(mechanics::total_energy(end, G).si_value())[0]});
    record("leapfrog_8000", median_ms([&] { (void)run(); }, 3));
  }
  // ---- mechanics: Hamiltonian flow of a pendulum H = p^2/2 + 1 - cos q for 200000 states, by automatic differentiation
  {
    using Coordinate = common::Length;
    using Momentum = mechanics::CanonicalMomentum<Coordinate>;
    using Time = SeriesQuantity<common::Time>;
    const std::int64_t n = 200000;
    const auto q = uniform(n, -3.0, 3.0), p = uniform(n, -2.0, 2.0);
    dump("hm_q", q); dump("hm_p", p);
    const auto state = mechanics::make_phase(SeriesQuantity<Coordinate>::from_si(vec(q, {n, 1})), SeriesQuantity<Momentum>::from_si(vec(p, {n, 1})));
    const auto energy = [](const SeriesQuantity<Coordinate> &qq, const SeriesQuantity<Momentum> &pp, const Time &) {
      return SeriesQuantity<common::Energy>::from_si(pp.si_value().square().mul(0.5).add(qq.si_value().cos().neg().add(1.0)).sum(-1, false));
    };
    const auto result = mechanics::hamiltonian(energy, state);
    dump("hm_h", flat(result.value.si_value()));
    dump("hm_dq", flat(result.flow.coordinate.si_value()));
    dump("hm_dp", flat(result.flow.momentum.si_value()));
    record("hamiltonian_2e5", median_ms([&] { (void)mechanics::hamiltonian(energy, state); }));
  }
  // ---- mechanics: symplectic step of the same pendulum, 100 steps of 0.05 for 20000 states
  {
    using Coordinate = common::Length;
    using Momentum = mechanics::CanonicalMomentum<Coordinate>;
    using Time = SeriesQuantity<common::Time>;
    const std::int64_t n = 20000;
    const auto q = uniform(n, -1.5, 1.5), p = uniform(n, -1.0, 1.0);
    dump("sy_q", q); dump("sy_p", p);
    const auto potential = [](const SeriesQuantity<Coordinate> &qq, const Time &) { return SeriesQuantity<common::Energy>::from_si(qq.si_value().cos().neg().add(1.0).sum(-1, false)); };
    const auto kinetic = [](const SeriesQuantity<Momentum> &pp, const Time &) { return SeriesQuantity<common::Energy>::from_si(pp.si_value().square().mul(0.5).sum(-1, false)); };
    const auto h = ScalarQuantity<common::Time>::from_si(0.05);
    const auto run = [&] {
      auto s = mechanics::make_phase(SeriesQuantity<Coordinate>::from_si(vec(q, {n, 1})), SeriesQuantity<Momentum>::from_si(vec(p, {n, 1})));
      for (int k = 0; k < 100; ++k) s = mechanics::symplectic_step(s, h, potential, kinetic);
      return s;
    };
    const auto s = run();
    dump("sy_q1", flat(s.coordinate().si_value()));
    dump("sy_p1", flat(s.momentum().si_value()));
    record("symplectic_2e4x100", median_ms([&] { (void)run(); }, 3));
    mechanics::VariationalOptions lean;
    lean.keep_graph = false;
    lean.track_higher_order = false;
    const auto run_lean = [&] {
      auto t = mechanics::make_phase(SeriesQuantity<Coordinate>::from_si(vec(q, {n, 1})), SeriesQuantity<Momentum>::from_si(vec(p, {n, 1})));
      for (int k = 0; k < 100; ++k) t = mechanics::symplectic_step(t, h, potential, kinetic, ScalarQuantity<common::Time>::from_si(0.0), lean);
      return t;
    };
    const auto t = run_lean();
    dump("sy_q2", flat(t.coordinate().si_value()));
    dump("sy_p2", flat(t.momentum().si_value()));
    record("symplectic_lean_2e4x100", median_ms([&] { (void)run_lean(); }, 3));
  }

  // ---- quantum: Schrodinger evolution of a 48-level system, 40 times
  const auto R = [](const Series &re) { return cplx(re, pluss::series::zeros_like(re)); };
  {
    const std::int64_t n = 48;
    const auto a = uniform(n * n, -1.0, 1.0), b = uniform(n * n, -1.0, 1.0), c0 = uniform(n, -1.0, 1.0), c1 = uniform(n, -1.0, 1.0);
    const auto A = vec(a, {n, n}), B = vec(b, {n, n});
    const auto H = cplx(A.add(A.transpose(0, 1)).mul(0.5), B.sub(B.transpose(0, 1)).mul(0.5));  // Hermitian
    const auto psi = cplx(vec(c0), vec(c1));
    const auto norm = std::sqrt(flat(psi.abs().square().sum())[0]);
    const auto psi0 = psi.div(norm);
    std::vector<double> ts(40);
    for (int i = 0; i < 40; ++i) ts[static_cast<std::size_t>(i)] = 0.1 * i;
    dump_complex("sc_h", H); dump_complex("sc_psi", psi0); dump("sc_t", ts);
    const auto hop = quantum::op(H);
    const auto ket = quantum::ket(psi0);
    const auto times = vec(ts);
    const auto states = quantum::schrod(hop, ket, times);
    dump_complex("sc_out", states.value());
    record("schrod_48x40", median_ms([&] { (void)quantum::schrod(hop, ket, times); }));
  }
  // ---- quantum: amplitude damping of a qubit by the Lindblad equation, 41 times to t = 8
  {
    const double gamma = 0.5;
    std::vector<double> ts(41);
    for (int i = 0; i < 41; ++i) ts[static_cast<std::size_t>(i)] = 0.2 * i;
    const double s = std::sqrt(0.5);
    const auto h = quantum::op(R(vec({0.0, 0.0, 0.0, 0.0}, {2, 2})));
    const auto rho0 = quantum::density(quantum::ket(R(vec({s, s}))));
    const auto lowering = quantum::op(R(vec({0.0, std::sqrt(gamma), 0.0, 0.0}, {2, 2})));  // sqrt(gamma) |0><1|
    quantum::SolveOptions options;
    options.steps_per_span = 64;
    dump("ld_t", ts); dump("ld_gamma", {gamma});
    const auto times = vec(ts);
    const auto rho = quantum::lindblad(h, rho0, times, std::vector<quantum::Op>{lowering}, options);
    dump_complex("ld_rho", rho.value());
    record("lindblad_2x41", median_ms([&] { (void)quantum::lindblad(h, rho0, times, std::vector<quantum::Op>{lowering}, options); }));
  }
  // ---- quantum: spectrum of a 200 x 200 Hermitian matrix; entropy of the reduced state of a 12 x 12 pure state; fidelity of two 16 x 16 mixed states
  {
    const std::int64_t n = 200;
    const auto a = uniform(n * n, -1.0, 1.0), b = uniform(n * n, -1.0, 1.0);
    const auto A = vec(a, {n, n}), B = vec(b, {n, n});
    const auto H = cplx(A.add(A.transpose(0, 1)).mul(0.5), B.sub(B.transpose(0, 1)).mul(0.5));
    dump_complex("sp_h", H);
    const auto hop = quantum::op(H);
    dump("sp_values", flat(quantum::spectrum(hop).values));
    record("spectrum_200", median_ms([&] { (void)quantum::spectrum(hop); }));
  }
  {
    const std::int64_t d = 12;
    const auto re = uniform(d * d, -1.0, 1.0), im = uniform(d * d, -1.0, 1.0);
    auto psi = cplx(vec(re), vec(im));
    psi = psi.div(std::sqrt(flat(psi.abs().square().sum())[0]));
    dump_complex("en_psi", psi);
    const auto state = quantum::density(quantum::ket(psi, {d, d}));
    const auto reduced = quantum::partial_trace(state, {0});
    dump_complex("en_reduced", reduced.value());
    dump("en_entropy", flat(quantum::entropy(reduced, 2.0)));
    record("partial_trace_entropy_12x12", median_ms([&] { (void)quantum::entropy(quantum::partial_trace(state, {0}), 2.0); }));
  }
  {
    const std::int64_t n = 16;
    const auto mixed = [&](const std::string &name) {
      const auto re = uniform(n * n, -1.0, 1.0), im = uniform(n * n, -1.0, 1.0);
      const auto M = cplx(vec(re, {n, n}), vec(im, {n, n}));
      const auto rho = M.matmul(M.transpose(0, 1).conj());
      const auto t = flat(pluss::series::eye(n, pluss::Config{}.with_dtype(f64)).mul(rho.real()).sum())[0];
      const auto r = rho.div(t);
      dump_complex(name, r);
      return quantum::op(r);
    };
    const auto left = mixed("fi_a"), right = mixed("fi_b");
    dump("fi_value", flat(quantum::fidelity(left, right)));
    record("fidelity_16", median_ms([&] { (void)quantum::fidelity(left, right); }));
  }
  return 0;
}
