#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  // Shards of 1 and 3 rows: the second counts three times as much.
  const std::vector<std::vector<pluss::Series>> packs{{pluss::make_series(std::vector<double>{1.0, 2.0}, {2}, cfg)},
                                                      {pluss::make_series(std::vector<double>{3.0, 6.0}, {2}, cfg)}};
  out.writeln("equal weights", par::average(packs)[0].items<double>());
  out.writeln("weights 1 and 3", par::average(packs, {1.0, 3.0})[0].items<double>());
  out.writeln("weights 10 and 30 (only the ratio counts)", par::average(packs, {10.0, 30.0})[0].items<double>());
}
