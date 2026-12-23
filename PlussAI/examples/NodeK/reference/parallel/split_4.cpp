#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  // Three rows cannot fill four shards.
  const pluss::Series batch = pluss::series::arange(0, 6, cfg).reshape({3, 2});
  try {
    (void)par::split(batch, 4);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
