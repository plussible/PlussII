#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace polymers = chemistry::polymers;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // how big is one chain? mean square end-to-end distance (nm^2) of a freely jointed chain of N bonds of 0.15 nm, and of a worm-like chain of contour length 1 um
  const auto n = vec({10.0, 100.0, 1000.0, 10000.0});
  out.writeln("number of bonds                       ", flat(n));
  out.writeln("freely jointed chain, <R^2> (nm^2)    ", flat(polymers::fjc_mean_square_end_to_end(n, 0.15)));
  const auto contour = vec({10.0, 50.0, 100.0, 1000.0});
  out.writeln("contour length (nm)                   ", flat(contour));
  out.writeln("worm-like chain, persistence 50 nm    ", flat(polymers::wlc_mean_square_end_to_end(contour, 50.0)));
}
