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
  // three infectious stages need two infectivities beta, two progression rates nu and three death rates d (the last stage is not infectious): wrong sizes are rejected
  try {
    epi::staged_rate(vec({0.0, 0.0, 0.0, 1.0}), vec({0.5, 0.3, 0.2}), vec({0.4, 0.3}), vec({0.1, 0.15, 0.2}), 0.1);
  } catch (const pluss::Error &e) {
    out.writeln("wrong rate lengths: ", e.message());
  }
  try {
    epi::staged_rate(vec({0.0, 1.0}), vec({}), vec({}), vec({0.1}), 0.1);
  } catch (const pluss::Error &e) {
    out.writeln("one stage: ", e.message());
  }
  // the correct sizes work: three stages, R0 from the next-generation matrix
  out.writeln("R0 with three stages ", flat(epi::reproduction_number(epi::staged_split(vec({0.5, 0.3}), vec({0.4, 0.3}), vec({0.1, 0.15, 0.2}), 0.1), vec({0.0, 0.0, 0.0, 1.0}))));
}
