#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace growth = biology::population::growth;

int main() {
  OutputEngine out;
  // growth laws check their arguments: a carrying capacity must be positive, a starting size too
  try {
    (void)growth::logistic(vec({1.5}), 0.7, 0.0, 2.0);
  } catch (const pluss::Error &e) {
    out.writeln("zero capacity:      ", e.message());
  }
  try {
    (void)growth::logistic(vec({-1.0}), 0.7, 10.0, 2.0);
  } catch (const pluss::Error &e) {
    out.writeln("negative start:     ", e.message());
  }
  try {
    (void)growth::gompertz_rate(vec({0.0}), 0.7, 10.0);
  } catch (const pluss::Error &e) {
    out.writeln("Gompertz at n = 0:  ", e.message());
  }
}
