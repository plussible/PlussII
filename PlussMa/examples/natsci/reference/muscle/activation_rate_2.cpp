#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const mus::Params p;
  const mus::Params slow{.activation_time = 0.03, .deactivation_time = 0.12};
  const auto a = pluss::make_series({0.0, 1.0}), e = pluss::make_series({1.0, 0.0});
  out.writeln("default =", mus::activation_rate(a, e, p).items<double>());
  out.writeln("slower  =", mus::activation_rate(a, e, slow).items<double>());
}
