#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace stiff = pluss::ma::natsci::common::stiff;

static pluss::Series robertson(const pluss::Series &y) {
  const pluss::Series a = y.select(-1, 0), b = y.select(-1, 1), c = y.select(-1, 2);
  const pluss::Series bc = b.mul(c).mul(1.0e4);
  const pluss::Series bb = b.square().mul(3.0e7);
  return a.mul(-0.04).add(bc).unsqueeze(-1).unite(std::vector<pluss::Series>{a.mul(0.04).sub(bc).sub(bb).unsqueeze(-1), bb.unsqueeze(-1)}, -1);
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2).with_sep(""));
  const pluss::Series y0 = pluss::make_series(std::vector<double>{1.0, 0.0, 0.0}, {3}).to(pluss::ScalarType::Float64);
  stiff::Options tight;
  tight.rtol = 1e-11;
  tight.atol = 1e-14;
  const auto reference = stiff::integrate(robertson, y0, 0.0, 40.0, tight);
  out.writeln("reference (rtol 1e-11): ", reference.steps, " steps");
  for (double rtol : {1e-3, 1e-6, 1e-9}) {
    stiff::Options options;
    options.rtol = rtol;
    options.atol = rtol * 1e-4;
    const auto r = stiff::integrate(robertson, y0, 0.0, 40.0, options);
    out.writeln("rtol ", rtol, ": ", r.steps, " steps (", r.rejected, " rejected), largest error ", r.y.sub(reference.y).abs().max().item<double>());
  }
}
