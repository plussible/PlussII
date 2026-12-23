#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace growth = biology::population::growth;

int main() {
  OutputEngine out;
  // an Allee threshold has to lie below the capacity
  try {
    (void)growth::strong_allee_rate(vec({3.0}), 1.0, 12.0, 10.0);
  } catch (const pluss::Error &e) {
    out.writeln("threshold above capacity: ", e.message());
  }
  try {
    (void)growth::theta_logistic_rate(vec({3.0}), 0.7, 10.0, 0.0);
  } catch (const pluss::Error &e) {
    out.writeln("theta of zero:            ", e.message());
  }
}
