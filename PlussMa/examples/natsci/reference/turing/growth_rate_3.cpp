#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tur = pluss::subsp::natsci::biology::spatial::turing;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const tur::Jacobian2 j{.fu = pluss::make_series({0.5}), .fv = pluss::make_series({1.0}), .gu = pluss::make_series({-1.5}), .gv = pluss::make_series({-1.0})};
  const auto db = pluss::make_series({1.0, 5.0, 20.0, 40.0}).unsqueeze(-1);
  const auto k2 = pluss::series::arange(0, 200, 1, pluss::ScalarType::Float64).mul(0.005).unsqueeze(0);
  const auto g = tur::growth_rate(j, pluss::make_series({1.0}), db, k2);
  out.writeln("shape =", g.sizes());
  out.writeln("largest growth rate =", g.amax(-1, false).items<double>());
}
