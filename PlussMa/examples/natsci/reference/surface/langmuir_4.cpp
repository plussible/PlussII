#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <vector>

namespace surface = pluss::subsp::natsci::chemistry;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace thermo = chemistry::thermo;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  const double gas_constant = thermo::gas_constant();
  try {
    chemistry::surface::langmuir(pluss::series::make({-1.0, 2.0}), 1.0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
  try {
    chemistry::surface::langmuir(pluss::series::make({1.0, 2.0}), -1.0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
