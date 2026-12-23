#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  // One part is the whole batch.
  const pluss::Series batch = pluss::series::arange(0, 6, cfg).reshape({3, 2});
  const auto whole = par::split(batch, 1);
  out.writeln("shards", whole.size(), "rows", whole[0].sizes()[0]);
}
