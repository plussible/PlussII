#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto sign = pluss::series::arange(0.0, 30.0, 1.0, pluss::ScalarType::Float64).remainder(2.0).mul(2.0).sub(1.0);
  const auto start = sign.mul(0.3).add(0.5);
  for (double d : {0.0, 0.1, 0.25, 0.5}) {
    auto n = start;
    for (int t = 0; t < 5; ++t)
      n = par::ring_step([](const pluss::Series &x) { return x; }, n, d);
    out.writeln("d =", d, " spread =", par::synchrony(n).item<double>(), " exact", 0.3 * std::pow(std::abs(1.0 - 2.0 * d), 5));
  }
}
