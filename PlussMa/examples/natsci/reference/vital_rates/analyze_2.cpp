#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace vr = pluss::subsp::natsci::biology::population::vital_rates;
namespace ipm = pluss::subsp::natsci::biology::population::ipm;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // 6000 individuals: survival logit -3 + 0.7 z, next size 1 + 0.8 z + Normal(0, 0.6), offspring Poisson(exp(-1.5 + 0.35 z)), recruits Normal(3, 0.8)
  const auto f64 = pluss::ScalarType::Float64;
  const std::int64_t n = 6000;
  const auto z = pluss::series::randn({n}, f64, 1).mul(1.5).add(5.0);
  const auto alive = pluss::series::rand({n}, f64, 2).lt(z.mul(0.7).sub(3.0).sigmoid()).to(f64);
  const auto next = z.mul(0.8).add(1.0).add(pluss::series::randn({n}, f64, 3).mul(0.6));
  const auto mu = z.mul(0.35).sub(1.5).exp();
  const auto u = pluss::series::rand({n}, f64, 4);
  auto term = mu.neg().exp();
  auto cdf = term;
  auto count = u.gt(cdf).to(f64);
  for (int k = 1; k < 30; ++k) {
    term = term.mul(mu).div(static_cast<double>(k));
    cdf = cdf.add(term);
    count = count.add(u.gt(cdf).to(f64));
  }
  const auto recruits = pluss::series::randn({600}, f64, 5).mul(0.8).add(3.0);
  const vr::Observations data{.size = z, .next_size = next, .survived = alive, .offspring = count, .recruit_size = recruits};
  const auto mesh = ipm::mesh(-2.0, 14.0, 200);
  const auto truth_kernel = [](const pluss::Series &zp, const pluss::Series &zc) {
    const auto survival = zc.mul(0.7).sub(3.0).sigmoid();
    const auto growth = ipm::gaussian_density(zp, zc.mul(0.8).add(1.0), pluss::make_series({0.6}));
    const auto fecundity = zc.mul(0.35).sub(1.5).exp();
    const auto recruit = ipm::gaussian_density(zp, pluss::make_series({3.0}), pluss::make_series({0.8}));
    return survival.mul(growth).add(fecundity.mul(recruit));
  };
  const auto fitted = vr::analyze(vr::fit(data), mesh);
  const auto exact = ipm::analyze(ipm::discretize(truth_kernel, mesh), mesh.h);
  out.writeln("mean stable size =", fitted.w.mul(mesh.nodes).sum().item<double>() * mesh.h, " true", exact.w.mul(mesh.nodes).sum().item<double>() * mesh.h);
  out.writeln("h sum w =", fitted.w.sum().item<double>() * mesh.h);
}
