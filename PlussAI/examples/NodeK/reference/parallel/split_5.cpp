#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  // Weights 3, 1, 1 share ten rows as 5, 3 and 2: every shard keeps a row, and the rest follow the weights.
  const pluss::Series batch = pluss::series::arange(0, 20, cfg).reshape({10, 2});
  const auto shards = par::split(batch, std::vector<double>{3.0, 1.0, 1.0});
  out.writeln(shards[0].sizes()[0], shards[1].sizes()[0], shards[2].sizes()[0]);
}
