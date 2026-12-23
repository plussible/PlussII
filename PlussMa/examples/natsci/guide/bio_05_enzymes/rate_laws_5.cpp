#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace enzymes = biology::systems::enzymes;
namespace kinetics = biology::systems::kinetics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a rate law sampled only at low substrate looks like it saturates; substrate inhibition shows itself later
  const auto s = vec({1.0, 3.0, 10.0, 30.0, 100.0, 300.0});
  out.writeln("substrate            ", s);
  out.writeln("Michaelis-Menten     ", kinetics::michaelis_menten(s, 10.0, 1.0));
  out.writeln("substrate inhibition ", enzymes::substrate_inhibition(s, 10.0, 1.0, 20.0));
}
