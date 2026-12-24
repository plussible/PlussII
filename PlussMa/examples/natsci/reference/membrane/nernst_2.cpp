#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace membrane = pluss::ma::natsci::biology::biophysics::membrane;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2).with_sep(""));
  // a valence for each ion: sodium, potassium, chloride, calcium
  const auto outside = vec({145.0, 4.0, 110.0, 2.0});
  const auto inside = vec({12.0, 140.0, 10.0, 0.0001});
  const auto valence = vec({1.0, 1.0, -1.0, 2.0});
  out.writeln("equilibrium voltages (mV) for Na, K, Cl, Ca = ", membrane::nernst(outside, inside, valence, 26.7));
}
