#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tur = pluss::subsp::natsci::biology::spatial::turing;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const tur::Jacobian2 j{.fu = pluss::make_series({0.5}), .fv = pluss::make_series({1.0}), .gu = pluss::make_series({-1.5}), .gv = pluss::make_series({-1.0})};
  const auto c = tur::turing_conditions(j, pluss::make_series({1.0}), pluss::make_series({20.0}));
  out.writeln("stable without diffusion =", c.stable_without_diffusion.to(pluss::ScalarType::Float64).items<double>(), " Turing unstable =", c.turing_unstable.to(pluss::ScalarType::Float64).items<double>());
  out.writeln("critical k^2 =", c.k2_critical.items<double>(), " band =", c.k2_lower.items<double>(), c.k2_upper.items<double>());
}
