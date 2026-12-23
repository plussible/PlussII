#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  // An undefined gradient adds nothing; a parameter undefined in every pack stays undefined.
  const std::vector<std::vector<pluss::Series>> packs{
      {pluss::make_series(std::vector<double>{1.0}, {1}, cfg), pluss::series::undefined()},
      {pluss::series::undefined(), pluss::series::undefined()},
      {pluss::make_series(std::vector<double>{2.0}, {1}, cfg), pluss::series::undefined()}};
  const auto sum = par::total(packs);
  out.writeln("first", sum[0].items<double>(), "second defined", sum[1].defined());
}
