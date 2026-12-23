#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  // Every dimension after the first stays as it is: eight pictures of one channel, 4 x 4 pixels.
  const pluss::Series pictures = pluss::series::randn({8, 1, 4, 4}, cfg, 1ULL);
  const auto shards = par::split(pictures, 2);
  out.writeln("first shard", shards[0].sizes(), "second shard", shards[1].sizes());
  out.writeln("shard 0 equals rows 0..3", shards[0].sub(pictures.slice(0, 0, 4)).abs().max().item<double>());
}
