#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace ec = pluss::ma::natsci::common::electrochem;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a reaction quotient of zero is not meaningful: the reaction quotient must be positive
  try {
    ec::nernst(vec({0.77}), vec({298.15}), 1.0, vec({0.0}));
  } catch (const pluss::Error &e) {
    out.writeln("zero quotient : ", e.message());
  }
  try {
    ec::nernst(vec({0.77}), vec({298.15}), 0.0, vec({1.0}));
  } catch (const pluss::Error &e) {
    out.writeln("zero electrons: ", e.message());
  }
  // a mistake that does not throw: the electron number in the wrong place changes the answer silently
  const auto good = ec::nernst(vec({0.0}), vec({298.15}), 2.0, vec({10.0}));
  const auto wrong = ec::nernst(vec({0.0}), vec({298.15}), 1.0, vec({10.0}));
  out.writeln("n = 2 (mV): ", flat(good.mul(1000.0)));
  out.writeln("n = 1 (mV): ", flat(wrong.mul(1000.0)));
}
