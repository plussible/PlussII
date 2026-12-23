#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace kinetics = biology::systems::kinetics;
namespace enzymes = biology::systems::enzymes;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a batch of three enzymes with different Vmax and Km, all at substrate 2: the coefficients are arrays too
  const auto s = vec({2.0, 2.0, 2.0});
  out.writeln("rate of three enzymes (Vmax 10, 20, 5; Km 1, 4, 0.5) = ", flat(kinetics::michaelis_menten(s, vec({10.0, 20.0, 5.0}), vec({1.0, 4.0, 0.5}))));
  // a reversible reaction: the rate changes sign as product builds up (Haldane: Keq = Vf Kp / (Vr Ks))
  const auto substrate = vec({5.0, 5.0, 5.0, 5.0});
  const auto product = vec({0.0, 5.0, 20.0, 50.0});
  out.writeln("product concentration                  ", flat(product));
  out.writeln("reversible Michaelis-Menten rate        ", flat(enzymes::reversible_michaelis_menten(substrate, product, 10.0, 2.0, 4.0, 4.0)));
  // tight-binding inhibition (Morrison): the fraction of the enzyme activity left when the inhibitor is comparable to the enzyme concentration
  out.writeln("fractional activity left (E = 1, I = 0.5, 1, 2, Ki = 0.1) = ", flat(enzymes::morrison(vec({1.0, 1.0, 1.0}), vec({0.5, 1.0, 2.0}), 0.1)));
}
