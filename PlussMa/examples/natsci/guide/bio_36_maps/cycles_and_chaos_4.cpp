#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace maps = biology::population::maps;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // period detection reads a settled orbit: two ways of getting it wrong, at r = 2.55 (true period 4)
  const auto f = [](const pluss::Series &x) { return maps::ricker(x, 2.55); };
  const auto start = vec({0.2});
  out.writeln("burn 2000, keep 64 : period ", flat(maps::detect_period(maps::attractor(f, start, 2000, 64), 16, 1e-6))[0]);
  out.writeln("burn 5, keep 64    : period ", flat(maps::detect_period(maps::attractor(f, start, 5, 64), 16, 1e-6))[0], "  (still in the transient)");
  out.writeln("tolerance 1e-12    : period ", flat(maps::detect_period(maps::attractor(f, start, 2000, 64), 16, 1e-12))[0]);
  try {
    maps::detect_period(maps::attractor(f, start, 2000, 8), 16, 1e-6);
  } catch (const pluss::Error &e) { out.writeln("error: ", e.message()); }
}
