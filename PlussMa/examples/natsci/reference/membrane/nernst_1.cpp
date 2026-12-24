#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace membrane = pluss::ma::natsci::biology::biophysics::membrane;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2).with_sep(""));
  // one valence for every ion: potassium in a cell, RT/F = 26.7 mV
  const auto outside = vec({4.0, 5.0, 10.0});
  const auto inside = vec({140.0, 140.0, 140.0});
  out.writeln("outside (mM)      ", outside);
  out.writeln("potassium (mV)    ", membrane::nernst(outside, inside, 1.0, 26.7));
}
