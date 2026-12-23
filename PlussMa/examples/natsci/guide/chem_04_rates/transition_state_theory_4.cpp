#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;

namespace rate = chemistry::rate_theory;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the barrier is in J/mol; typing it in kJ/mol is a thousandfold error in the exponent
  const auto temperature = vec({300.0});
  out.writeln("80000 J/mol     ", rate::eyring_rate(vec({80000.0}), temperature));
  out.writeln("80 (kJ typed)   ", rate::eyring_rate(vec({80.0}), temperature));
}
