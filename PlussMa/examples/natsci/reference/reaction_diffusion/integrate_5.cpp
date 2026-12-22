#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sp = pluss::subsp::natsci::biology::spatial;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto g = sp::box({100}, {1.0});
  const auto u0 = pluss::series::ones({1, 100}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64));
  try {
    sp::integrate(u0, pluss::make_series({1.0}), g, sp::Reaction{}, 0.0, 1.0, 10);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
