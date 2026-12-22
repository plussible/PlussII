#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto m = pluss::make_series({0.5, 0.5, 0.3, 0.4,  0.4, 0.6, 0.2, 0.3}).reshape({2, 2, 2});
  const demo::Environment env{.matrices = m, .prob = pluss::make_series({0.5, 0.5})};
  try {
    demo::simulate_growth(env, 10, 0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
