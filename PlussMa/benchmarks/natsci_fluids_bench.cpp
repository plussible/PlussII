// Fluids and common benchmark: runs the pluss side of natsci_fluids_vs_numpy.py.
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
namespace spatial = common::spatial;
namespace spectral = spatial::spectral;
namespace fluids = pluss::subsp::natsci::physics::fluids;
namespace gas = fluids::gas;
namespace reacting = gas::reacting;
namespace chemistry = pluss::subsp::natsci::chemistry;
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
void dump(const std::string &name, const std::vector<double> &v) {
  std::ofstream f(work + "/" + name + ".bin", std::ios::binary);
  f.write(reinterpret_cast<const char *>(v.data()), static_cast<std::streamsize>(v.size() * sizeof(double)));
}
template <class Fn> double median_ms(Fn &&fn, int rounds = 5) {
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
auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
} // namespace

int main(int argc, char **argv) {
  work = argc > 1 ? argv[1] : "/tmp/natsci_fluids";
  std::string cmd = "mkdir -p " + work;
  if (std::system(cmd.c_str()) != 0) return 1;
  times_file.open(work + "/pluss_times.txt");

  // ---- spectral: forward transform and Poisson solve on a 512 x 512 periodic plane
  {
    const std::int64_t n = 512;
    const double h = 1.0 / static_cast<double>(n);
    const auto grid = spatial::make_periodic_grid({n, n}, {ScalarQuantity<common::Length>::from_si(h), ScalarQuantity<common::Length>::from_si(h)});
    const auto u = uniform(n * n, -1.0, 1.0);
    dump("sp_u", u);
    const auto field = pluss::series::make(u, {n, n}).to(f64);
    const auto spectrum = spectral::forward(field, grid);
    dump("sp_fwd_re", flat(spectrum.real()));
    dump("sp_fwd_im", flat(spectrum.imag()));
    record("forward_512", median_ms([&] { (void)spectral::forward(field, grid); }));
    const auto solved = spectral::solve(spatial::laplacian(field, grid), grid, false);
    // the right-hand side of the solve is the compact Laplacian of the field; the answer is the field without its mean
    dump("sp_solve_roundtrip", flat(solved));
    const auto rhs = pluss::series::make(uniform(n * n, -1.0, 1.0), {n, n}).to(f64);
    dump("sp_rhs", flat(rhs));
    dump("sp_solve", flat(spectral::solve(rhs, grid, false)));
    dump("sp_solve_wide", flat(spectral::solve(rhs, grid, true)));
    record("solve_512", median_ms([&] { (void)spectral::solve(rhs, grid, false); }));
  }
  // ---- incompressible flow: the Taylor-Green vortex on 64 x 64 points, nu = 0.1, 100 steps of 0.01
  {
    const std::int64_t n = 64;
    const double two_pi = 2.0 * std::numbers::pi, nu = 0.1;
    const auto h = ScalarQuantity<common::Length>::from_si(two_pi / static_cast<double>(n));
    const auto grid = spatial::make_periodic_grid({n, n}, {h, h});
    const auto coord = [&](std::int64_t axis) {
      std::vector<std::int64_t> view(2, 1);
      view[static_cast<std::size_t>(axis)] = n;
      return pluss::series::arange(0, n, 1, f64).add(0.5).mul(two_pi / static_cast<double>(n)).reshape(view).expand({n, n}, true);
    };
    const auto x = coord(0), y = coord(1);
    const auto u = x.cos().neg().mul(y.sin()), v = x.sin().mul(y.cos());
    const auto velocity = u.unsqueeze(0).unite(std::vector<Series>{v.unsqueeze(0)}, 0);
    const auto start = fluids::make_state(SeriesQuantity<common::Speed>::from_si(velocity), SeriesQuantity<common::Pressure>::from_si(u.mul(0.0)), grid);
    const auto density = ScalarQuantity<fluids::Density>::from_si(1.0);
    const auto viscosity = ScalarQuantity<fluids::KinematicViscosity>::from_si(nu);
    const auto run = [&] { return fluids::evolve(start, grid, density, viscosity, seconds(0.0), seconds(0.01), 100); };
    const auto path = run();
    const auto vel = path.trajectory.state().get<common::Speed>("velocity").si_value();
    dump("tg_last", flat(vel.select(0, 100)));
    dump("tg_energy", flat(vel.square().sum(1, false).mean({-2, -1}, false).mul(0.5)));
    record("taylor_green_64x100", median_ms([&] { (void)run(); }, 3));
  }
  // ---- compressible flow: the Sod shock tube to t = 0.2 with HLLC and the MC limiter, 400 and 800 cells
  for (const std::int64_t n : {400, 800}) {
    const auto grid = spatial::make_box_grid({n}, {ScalarQuantity<common::Length>::from_si(1.0 / static_cast<double>(n))});
    const auto x = pluss::series::arange(0, n, 1, f64).add(0.5).mul(1.0 / static_cast<double>(n));
    const auto left = x.lt(0.5).to(f64);
    const auto rho = left.mul(0.875).add(0.125), p = left.mul(0.9).add(0.1);
    const auto tube = gas::make(SeriesQuantity<gas::Density>::from_si(rho), SeriesQuantity<gas::MomDensity>::from_si(pluss::series::zeros({1, n}, f64)), SeriesQuantity<gas::EnergyDensity>::from_si(p.div(0.4)), grid);
    const auto closed = gas::bounds(grid, {gas::slip(spatial::Face{0, spatial::Side::Low}), gas::slip(spatial::Face{0, spatial::Side::High})});
    gas::RunOptions options;
    options.step.flux = gas::FluxScheme::Hllc;
    options.step.recon = gas::Recon::Mc;
    const auto run = [&] { return gas::evolve_to(tube, grid, closed, seconds(0.0), seconds(0.2), gas::Model{}, options); };
    const auto path = run();
    const auto r = path.trajectory.state().get<gas::Density>("density").si_value();
    const auto m = path.trajectory.state().get<gas::MomDensity>("momentum").si_value();
    const auto e = path.trajectory.state().get<gas::EnergyDensity>("energy").si_value();
    const std::int64_t last = r.size(0) - 1;
    const auto rl = r.select(0, last), ml = m.select(0, last).select(0, 0), el = e.select(0, last);
    const auto ul = ml.div(rl), pl = el.sub(ml.mul(ul).mul(0.5)).mul(0.4);
    const std::string tag = "sod" + std::to_string(n);
    dump(tag + "_rho", flat(rl)); dump(tag + "_u", flat(ul)); dump(tag + "_p", flat(pl));
    dump(tag + "_steps", {static_cast<double>(path.steps)});
    dump(tag + "_mass", {flat(r.select(0, last).sum().sub(r.select(0, 0).sum()))[0]});
    record(tag, median_ms([&] { (void)run(); }, 3));
  }
  // ---- reacting flow: the chemistry of one step in 10000 cells, F + O -> P with equal molar concentrations
  {
    const std::int64_t cells = 10000;
    const auto data_for = [](const char *name, double mass, double a6, const char *element) {
      chemistry::thermo::SpeciesData value;
      value.name = name; value.composition = {{element, 1.0}}; value.molar_mass = mass;
      value.t_min = 200.0; value.t_mid = 1000.0; value.t_max = 5000.0;
      value.low = {3.5, 0.0, 0.0, 0.0, 0.0, a6, 0.0}; value.high = value.low;
      return value;
    };
    std::vector<chemistry::thermo::SpeciesData> data{data_for("F", 0.002, 0.0, "F"), data_for("O", 0.032, 0.0, "O"), data_for("P", 0.034, -3000.0, "P")};
    chemistry::kinetics::ReactionSpec reaction;
    reaction.reactants = {{"F", 1.0}, {"O", 1.0}}; reaction.products = {{"P", 1.0}};
    reaction.a = 20.0; reaction.reversible = false;
    const reacting::Model model(chemistry::kinetics::Mechanism(data, {reaction}, pluss::series::make({300.0}).to(f64)));
    const auto grid = spatial::make_periodic_grid({cells}, {ScalarQuantity<common::Length>::from_si(1.0 / static_cast<double>(cells))});
    // the fuel fraction runs from 0.005 to 0.05 over the cells; the oxidizer is chosen so that the molar concentrations are equal; the rest is product
    const auto yf = pluss::series::arange(0, cells, 1, f64).mul(0.045 / static_cast<double>(cells - 1)).add(0.005);
    const auto yo = yf.mul(16.0);
    const auto yp = yf.add(yo).neg().add(1.0);
    const auto fractions = yf.unsqueeze(0).unite(std::vector<Series>{yo.unsqueeze(0), yp.unsqueeze(0)}, 0);
    const auto state = reacting::primitive(SeriesQuantity<gas::Density>::from_si(pluss::series::full({cells}, 0.7, f64)), SeriesQuantity<common::Speed>::from_si(pluss::series::zeros({1, cells}, f64)),
                                           SeriesQuantity<common::Temperature>::from_si(pluss::series::full({cells}, 1200.0, f64)), fractions, grid, model);
    dump("re_yf", flat(yf));
    const auto result = reacting::react(state, grid, seconds(0.004), model);
    dump("re_partial", flat(result.state.partial_density().si_value()));
    dump("re_temperature", flat(reacting::temperature(result.state, grid, model).si_value()));
    dump("re_steps", {static_cast<double>(result.steps)});
    common::stiff::Options tight;
    tight.rtol = 1e-10;
    tight.atol = 1e-14;
    const auto fine = reacting::react(state, grid, seconds(0.004), model, tight);
    dump("re_partial_tight", flat(fine.state.partial_density().si_value()));
    dump("re_temperature_tight", flat(reacting::temperature(fine.state, grid, model).si_value()));
    dump("re_steps_tight", {static_cast<double>(fine.steps)});
    record("react_1e4", median_ms([&] { (void)reacting::react(state, grid, seconds(0.004), model); }, 3));
  }
  return 0;
}
