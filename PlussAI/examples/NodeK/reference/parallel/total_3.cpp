#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  // No packs, or gradients of different shapes, cannot be added.
  try {
    (void)par::total({});
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  try {
    (void)par::total({{pluss::series::ones({2}, cfg)}, {pluss::series::ones({3}, cfg)}});
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
