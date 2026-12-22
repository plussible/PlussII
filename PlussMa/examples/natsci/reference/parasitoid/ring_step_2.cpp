#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto logistic = [](const pluss::Series &x) { return x.mul(x.neg().add(1.0)).mul(3.9); };
  auto n = pluss::series::full({9}, 0.5, pluss::ScalarType::Float64);
  n = pluss::series::where(pluss::series::arange(0.0, 9.0, 1.0, pluss::ScalarType::Float64).eq(4.0), n.mul(0.0).add(0.8), n);
  out.writeln("before =", n.items<double>());
  out.writeln("after  =", par::ring_step(logistic, n, 0.4).items<double>());
}
