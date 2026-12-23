#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;

namespace polymers = chemistry::polymers;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the degree of polymerization 1/(1 - p) needs the conversion p as a fraction, and it grows without bound as p approaches 1
  out.writeln("p = 0.9, 0.99, 0.999, 0.9999    ", flat(polymers::carothers_degree_of_polymerization(vec({0.9, 0.99, 0.999, 0.9999}))));
  for (double p : {1.0, 95.0}) {
    try {
      out.writeln("p = ", p, "   ", flat(polymers::carothers_degree_of_polymerization(vec({p}))));
    } catch (const pluss::Error &e) {
      out.writeln("p = ", p, ": ", e.message());
    }
  }
}
