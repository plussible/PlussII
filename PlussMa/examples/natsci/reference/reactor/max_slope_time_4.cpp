#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace rx = pluss::ma::natsci::chemistry::reactor;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a path needs at least three samples, and as many as there are times
  try { (void)rx::max_slope_time(vec({0.0, 1e-4}), vec({1000.0, 2500.0})); } catch (const pluss::Error &e) { out.writeln(e.message()); }
  try { (void)rx::max_slope_time(vec({0.0, 1e-4, 2e-4}), vec({1000.0, 2500.0})); } catch (const pluss::Error &e) { out.writeln(e.message()); }
  try { (void)rx::max_slope_time(pluss::series::make({{0.0, 1e-4}, {2e-4, 3e-4}}).to(pluss::ScalarType::Float64), vec({1000.0, 2500.0})); } catch (const pluss::Error &e) { out.writeln(e.message()); }
}
