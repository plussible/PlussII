#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  // The gradients of a loss that is a sum over rows add up.
  const std::vector<std::vector<pluss::Series>> packs{{pluss::make_series(std::vector<double>{1.0, 2.0}, {2}, cfg)},
                                                      {pluss::make_series(std::vector<double>{3.0, 6.0}, {2}, cfg)},
                                                      {pluss::make_series(std::vector<double>{5.0, 10.0}, {2}, cfg)}};
  out.writeln("sum", par::total(packs)[0].items<double>(), "mean", par::average(packs)[0].items<double>());
}
