#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const sg::Logistic model{.r = 1.0, .k = 100.0, .s = 0.5};
  const auto x0 = pluss::series::full({20000}, std::log(80.0), pluss::ScalarType::Float64);
  const auto path = sg::simulate(model.drift(), model.diffusion(), x0, 25.0, 5, 500, 5);
  const auto n = path.x.select(0, 5).exp();
  out.writeln("persistent =", model.persistent());
  out.writeln("simulated mean =", n.mean().item<double>(), " theory", model.mean());
  out.writeln("simulated var  =", n.var().item<double>(), " theory", model.variance());
}
