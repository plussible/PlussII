#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  // A weight that is not positive is an error.
  const pluss::Series batch = pluss::series::arange(0, 20, cfg).reshape({10, 2});
  try {
    (void)par::split(batch, std::vector<double>{1.0, -1.0});
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
