#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace sp = pluss::ma::natsci::chemistry::spectroscopy;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::vector<double> v, std::int64_t r, std::int64_t c) { return pluss::make_series(v, {r, c}).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const auto x = vec({0.0, 1.0});
  // a zero Gaussian width and a negative Lorentzian width are rejected
  try {
    sp::voigt(x, vec({0.0, 0.0}), vec({0.0, 0.0}), vec({1.0, 1.0}));
  } catch (const pluss::Error &e) {
    out.writeln("zero sigma     : ", e.message());
  }
  try {
    sp::voigt(x, vec({0.0, 0.0}), vec({1.0, 1.0}), vec({-1.0, -1.0}));
  } catch (const pluss::Error &e) {
    out.writeln("negative gamma : ", e.message());
  }
  // the area of a Lorentzian line on a window of 10, 100 and 1000 half-widths: the missing tail is 2 / (pi * window)
  for (int half : {10, 100, 1000}) {
    std::vector<double> g;
    for (int i = -half * 10; i <= half * 10; ++i) g.push_back(i * 0.1);
    const auto xs = vec(g);
    const auto area = sp::lorentzian(xs, xs.mul(0.0), xs.mul(0.0).add(1.0)).sum().item<double>() * 0.1;
    out.writeln("window +-", std::to_string(half), " half-widths: area ", std::vector<double>{area});
  }
}
