#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pva = pluss::subsp::natsci::biology::population::count_pva;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // 40 yearly censuses of a population whose log abundance has drift 0.01 and variance 0.02 per year, observed with error variance 0.01
  const std::int64_t n = 40;
  const auto change = pluss::series::randn({n}, pluss::ScalarType::Float64, 11).mul(std::sqrt(0.02)).add(0.01);
  const auto truth = change.cumsum(0, false).add(std::log(150.0));
  const auto noise = pluss::series::randn({n}, pluss::ScalarType::Float64, 12).mul(std::sqrt(0.01));
  const auto counts = truth.add(noise).exp();
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const auto keep = pluss::series::arange(0.0, 40.0, 1.0, pluss::ScalarType::Float64).remainder(5.0).ne(2.0);
  const auto sparse = pluss::series::where(keep, counts, counts.mul(0.0).add(nan));
  const auto f = pva::fit(sparse);
  out.writeln("mu =", f.parameters.mu, " sigma2 =", f.parameters.sigma2, " eta2 =", f.parameters.eta2);
  out.writeln("smoothed sd at steps 0..5 after the first census =", f.smoothed_sd.slice(0, 0, 6, 1).items<double>());
  out.writeln("filtered ln N at the last census =", f.filtered_mean, " variance", f.filtered_var);
}
