#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace population = biology::population;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace demography = population::demography;
namespace structured = population::structured;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a population can first grow or shrink faster than lambda before it settles: transient amplification
  const auto matrix = mat({{0.0, 6.0}, {0.05, 0.0}});   // newborns are produced by adults, but few survive to be adults
  const auto big = mat({{0.0, 0.0, 12.0}, {0.9, 0.0, 0.0}, {0.0, 0.95, 0.0}});
  out.writeln("lambda, matrix 1 = ", flat(structured::dominant(matrix).lambda));
  const auto a1 = demography::amplification(matrix, 10);
  out.writeln("first-step amplification = ", flat(a1.first_step), ", largest within 10 years = ", flat(a1.maximum), " at year ", flat(a1.time_of_maximum));
  out.writeln("lambda, matrix 2 = ", flat(structured::dominant(big).lambda));
  const auto a2 = demography::amplification(big, 10);
  out.writeln("first-step amplification = ", flat(a2.first_step), ", largest within 10 years = ", flat(a2.maximum), " at year ", flat(a2.time_of_maximum));
  out.writeln("damping ratio of matrix 2 = ", flat(demography::damping_ratio(big)));
}
