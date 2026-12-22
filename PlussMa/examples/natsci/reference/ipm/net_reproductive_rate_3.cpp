#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto mesh = ipm::mesh(-6.0, 10.0, 200);
  const auto fecundity = pluss::make_series({0.1, 0.2, 0.5}).reshape({3, 1, 1});
  const auto growth = [&](const pluss::Series &zprime, const pluss::Series &z) {
    return ipm::gaussian_density(zprime, z.mul(0.5).add(1.0), pluss::make_series({1.0})).mul(0.8);
  };
  const auto offspring = [&](const pluss::Series &zprime, const pluss::Series &z) {
    return ipm::gaussian_density(zprime, z.mul(0.0).add(1.0), pluss::make_series({1.0})).mul(fecundity);
  };
  out.writeln("R0 =", ipm::net_reproductive_rate(ipm::discretize(growth, mesh), ipm::discretize(offspring, mesh)).items<double>());
}
