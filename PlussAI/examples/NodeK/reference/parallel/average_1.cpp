#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  // Two replicas, a weight and a bias each: the mean of every gradient.
  const std::vector<std::vector<pluss::Series>> packs{
      {pluss::make_series(std::vector<double>{1.0, 2.0}, {2}, cfg), pluss::make_series(std::vector<double>{4.0}, {1}, cfg)},
      {pluss::make_series(std::vector<double>{3.0, 6.0}, {2}, cfg), pluss::make_series(std::vector<double>{8.0}, {1}, cfg)}};
  const auto mean = par::average(packs);
  out.writeln("weight", mean[0].items<double>(), "bias", mean[1].items<double>());
}
