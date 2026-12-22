#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto mesh = ipm::mesh(-6.0, 10.0, 300);
  const auto growth = [&](const pluss::Series &zprime, const pluss::Series &z) {
    return ipm::gaussian_density(zprime, z.mul(0.5).add(1.0), pluss::make_series({1.0})).mul(0.8);
  };
  for (double fecundity : {0.1, 0.2, 0.5}) {
    const auto offspring = [&](const pluss::Series &zprime, const pluss::Series &z) {
      return ipm::gaussian_density(zprime, z.mul(0.0).add(1.0), pluss::make_series({1.0})).mul(fecundity);
    };
    const auto p = ipm::discretize(growth, mesh), f = ipm::discretize(offspring, mesh);
    out.writeln("fecundity =", fecundity, " R0 =", ipm::net_reproductive_rate(p, f).item<double>(), " lambda =", ipm::analyze(p.add(f), mesh.h).lambda.item<double>());
  }
}
