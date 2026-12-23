#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace ec = pluss::ma::natsci::common::electrochem;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const auto t = vec({333.15});
  // asking for a current at or above the limiting current
  try {
    ec::polarisation_voltage(vec({1.3e4}), vec({1.18}), 1.0, 0.5, 5e-5, 1.2e4, 2.0, t);
  } catch (const pluss::Error &e) {
    out.writeln("beyond limit: ", e.message());
  }
  // the symmetric curve has i(-eta) = -i(eta); an asymmetric one does not
  const auto s = ec::butler_volmer(vec({0.1, -0.1}), 1.0, 0.5, 0.5, vec({298.15, 298.15}));
  const auto a = ec::butler_volmer(vec({0.1, -0.1}), 1.0, 0.8, 0.2, vec({298.15, 298.15}));
  out.writeln("symmetric  +0.1 / -0.1 V : ", flat(s));
  out.writeln("asymmetric +0.1 / -0.1 V : ", flat(a));
  // the Tafel slope at one overpotential is not the slope at low overpotential, where the curve is still linear
  const auto low = ec::butler_volmer(vec({0.005, 0.01}), 10.0, 0.5, 0.5, vec({298.15, 298.15}));
  out.writeln("ratio of currents at 0.005 and 0.010 V : ", std::vector<double>{flat(low)[1] / flat(low)[0]});
}
