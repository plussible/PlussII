#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto logistic = [](const pluss::Series &x) { return x.mul(x.neg().add(1.0)).mul(3.9); };
  const auto angle = pluss::series::arange(0.0, 9.0, 1.0, pluss::ScalarType::Float64).mul(2.0 * std::numbers::pi / 9.0);
  const auto n = angle.sin().mul(0.2).add(0.5);
  for (double d : {0.0, 0.2, 0.5})
    out.writeln("d =", d, " first patches =", par::ring_step(logistic, n, d).slice(0, 0, 4, 1).items<double>());
}
