#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace common = pluss::ma::natsci::common;
namespace units = common::units;
using pluss::Series;
static std::vector<double> flat(const Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  using L = common::ScalarQuantity<common::Length>;
  try {
    const common::Measurement<common::Length> bad(L::from(5.0, units::metre), L::from(-0.2, units::metre));
  } catch (const pluss::Error &e) {
    out.writeln("negative uncertainty: ", e.message());
  }
  try {
    const common::Measurement<common::Length> bad(L::from(std::nan(""), units::metre), L::from(0.2, units::metre));
    out.writeln("NaN value accepted");
  } catch (const pluss::Error &e) {
    out.writeln("NaN value:            ", e.message());
  }
  try {
    const common::Measurement<common::Length> bad(L::from(5.0, units::metre), L::from(std::nan(""), units::metre));
  } catch (const pluss::Error &e) {
    out.writeln("NaN uncertainty:      ", e.message());
  }
  using Ls = common::SeriesQuantity<common::Length>;
  try {
    const common::Measurement<common::Length, Series> bad(Ls::from_si(pluss::series::make({1.0, 2.0, 3.0})), Ls::from_si(pluss::series::make({0.1, 0.1})));
  } catch (const pluss::Error &e) {
    out.writeln("length mismatch:      ", e.message());
  }
}
