#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  // Ten rows over three shards: 4, 3, 3.
  const pluss::Series batch = pluss::series::arange(0, 10, cfg).reshape({10, 1});
  for (const pluss::Series& shard : par::split(batch, 3)) out.writeln("shard", shard.sizes(), "first value", shard.select(0, 0).items<double>());
}
