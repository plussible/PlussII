#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace membrane = pluss::ma::natsci::biology::biophysics::membrane;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2).with_sep(""));
  // a zero valence in the Series is rejected, and so is a concentration that is not positive
  try { (void)membrane::nernst(vec({145.0, 4.0}), vec({12.0, 140.0}), vec({1.0, 0.0}), 26.7); } catch (const pluss::Error &e) { out.writeln(e.message()); }
  try { (void)membrane::nernst(vec({145.0}), vec({0.0}), vec({1.0}), 26.7); } catch (const pluss::Error &e) { out.writeln(e.message()); }
  try { (void)membrane::nernst(vec({145.0}), vec({12.0}), 0.0, 26.7); } catch (const pluss::Error &e) { out.writeln(e.message()); }
}
