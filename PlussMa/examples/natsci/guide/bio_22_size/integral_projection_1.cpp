#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <algorithm>
#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
namespace population = biology::population;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace ipm = population::ipm;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // plants classified by size z in [0, 10]. Survival rises with size (logistic), growth is Gaussian about 0.9 z + 0.7, and the plants produce seedlings that start small
  const auto m = ipm::mesh(0.0, 10.0, 100);
  const ipm::Kernel kernel = [](const pluss::Series &zp, const pluss::Series &z) {
    const auto survival = z.sub(3.0).mul(-1.0).exp().add(1.0).reciprocal();                 // 1 / (1 + exp(-(z - 3)))
    const auto growth = ipm::gaussian_density(zp, z.mul(0.9).add(0.7), z.mul(0.0).add(0.8));
    const auto fecundity = z.mul(0.15).mul(ipm::gaussian_density(zp, z.mul(0.0).add(1.0), z.mul(0.0).add(0.5)));   // bigger plants make more seedlings
    return survival.mul(growth).add(fecundity);
  };
  const auto a = ipm::discretize(kernel, m);
  const auto result = ipm::analyze(a, m.h);
  out.writeln("growth rate lambda        = ", flat(result.lambda));
  out.writeln("mean size of the stable population = ", flat(ipm::mean_size(result.w, m)));
  out.writeln("variance of the stable sizes       = ", flat(ipm::variance_size(result.w, m)));
  out.writeln("converged = ", result.converged ? "yes" : "no");
}
