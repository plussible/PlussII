#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pva = pluss::subsp::natsci::biology::population::count_pva;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto change = pluss::series::randn({30}, pluss::ScalarType::Float64, 21).mul(std::sqrt(0.01)).sub(0.05);
  const auto counts = change.cumsum(0, false).add(std::log(150.0)).exp();
  const auto f = pva::fit(counts);
  out.writeln("fitted mu =", f.parameters.mu);
  out.writeln("ultimate risk of falling to 50 =", pva::ultimate_extinction_risk(f, 50.0));
}
