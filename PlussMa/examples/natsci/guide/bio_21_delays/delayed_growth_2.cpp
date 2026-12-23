#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <algorithm>
#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
namespace population = biology::population;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace delay = population::delay;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the linearised equation x' = -a x - b x(t - tau): the rightmost root of lambda + a + b e^{-lambda tau} = 0 decides stability (negative real part: stable)
  const auto tau = vec({0.5, 1.0, 1.5, 1.6, 2.0, 3.0});
  const auto root = delay::rightmost_root(tau.mul(0.0), tau.mul(0.0).add(1.0), tau);   // a = 0, b = 1: the delayed logistic around its steady state
  out.writeln("delay                    ", flat(tau));
  out.writeln("real part of the root    ", flat(root.re));
  out.writeln("imaginary part (angular frequency) ", flat(root.im));
  out.writeln("period of the oscillation (2 pi / frequency) ", flat(root.im.reciprocal().mul(6.283185307179586)));
}
