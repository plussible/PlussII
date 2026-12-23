#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace epi = biology::epidemiology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a disease with a chain of infectious stages: the early stage is the most infectious. Stage i passes to stage i+1 at rate nu_i; deaths d_i
  const auto beta = vec({0.5, 0.3, 0.2}), nu = vec({0.4, 0.3, 0.2}), d = vec({0.1, 0.15, 0.2, 0.3});
  const auto split = epi::staged_split(beta, nu, d, 0.1);
  const auto dfe = vec({0.0, 0.0, 0.0, 0.0, 1.0});
  out.writeln("infected compartments    ", std::vector<double>{static_cast<double>(split.infected)});
  const auto k = epi::next_generation(split, dfe);
  out.writeln("first row of F V^-1       ", flat(k.select(0, 0)));
  out.writeln("reproduction number       ", flat(epi::reproduction_number(split, dfe)));
  // by hand: infectiousness accumulated over the stages, each stage weighted by the chance of reaching it and the time spent in it
  const double s1 = 0.4 + 0.1, s2 = 0.3 + 0.15, s3 = 0.2 + 0.2;
  const double hand = 0.5 / s1 + 0.4 / s1 * 0.3 / s2 + 0.4 / s1 * 0.3 / s2 * 0.2 / s3;
  out.writeln("by hand                   ", std::vector<double>{hand});
}
