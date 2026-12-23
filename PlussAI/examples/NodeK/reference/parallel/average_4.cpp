#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  // Packs of different lengths cannot be combined; neither can a weight that is not positive.
  const std::vector<std::vector<pluss::Series>> uneven{{pluss::series::ones({2}, cfg)}, {}};
  try {
    (void)par::average(uneven);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  try {
    (void)par::average({{pluss::series::ones({2}, cfg)}, {pluss::series::ones({2}, cfg)}}, {1.0, 0.0});
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
