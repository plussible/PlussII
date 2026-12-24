#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace membrane = pluss::ma::natsci::biology::biophysics::membrane;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2).with_sep(""));
  // the valences broadcast against concentrations with a leading axis: three cells, four ions
  const auto outside = vec({145.0, 4.0, 110.0, 2.0}).unsqueeze(0).expand({3, 4}).contiguous();
  const auto inside = vec({12.0, 140.0, 10.0, 0.0001}).unsqueeze(0).mul(vec({1.0, 0.8, 1.5}).unsqueeze(-1));
  const auto valence = vec({1.0, 1.0, -1.0, 2.0});
  out.writeln("shape ", membrane::nernst(outside, inside, valence, 26.7).sizes()[0], " x ", membrane::nernst(outside, inside, valence, 26.7).sizes()[1]);
  out.writeln("voltages (mV), a row per cell");
  const auto e = membrane::nernst(outside, inside, valence, 26.7);
  for (int i = 0; i < 3; ++i) out.writeln(e.select(0, i));
}
