#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <vector>

namespace surface = pluss::subsp::natsci::chemistry;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace thermo = chemistry::thermo;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  const double gas_constant = thermo::gas_constant();
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto p = pluss::series::make({1.0, 4.0, 16.0});
  const auto q = chemistry::surface::freundlich(p, 3.0, 2.0);
  out.writeln("loading =", flat(q));
  out.writeln("log-log slope between the first two =", std::log(flat(q)[1] / flat(q)[0]) / std::log(4.0));
}
