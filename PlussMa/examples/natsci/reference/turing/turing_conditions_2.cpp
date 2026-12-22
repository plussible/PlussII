#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tur = pluss::subsp::natsci::biology::spatial::turing;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const tur::Jacobian2 j{.fu = pluss::make_series({0.5}), .fv = pluss::make_series({1.0}), .gu = pluss::make_series({-1.5}), .gv = pluss::make_series({-1.0})};
  const auto db = pluss::make_series({1.0, 5.0, 20.0, 40.0});
  const auto c = tur::turing_conditions(j, pluss::make_series({1.0}), db);
  out.writeln("db =", db.items<double>());
  out.writeln("Turing unstable =", c.turing_unstable.to(pluss::ScalarType::Float64).items<double>());
  out.writeln("band lower =", c.k2_lower.items<double>());
  out.writeln("band upper =", c.k2_upper.items<double>());
}
