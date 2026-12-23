#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace epi = biology::epidemiology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // gamma is a rate (per day), not the length of the infectious period: an infectious period of 5 days is gamma = 1/5
  const auto s0 = vec({0.99}), i0 = vec({0.01});
  for (double gamma : {0.2, 5.0}) {
    const double sigma = 0.5 / gamma;
    out.writeln("gamma = ", gamma, ": contact number ", sigma, ", susceptible left ", flat(epi::final_susceptible(vec({sigma}), s0, i0)));
  }
  // below the threshold no epidemic takes off
  out.writeln("sigma = 0.8, peak infective ", flat(epi::peak_infective(vec({0.8}), s0, i0)));
}
