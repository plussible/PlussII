#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <algorithm>
#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace membrane = biology::biophysics::membrane;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2).with_sep(""));
  // an action potential: the Hodgkin-Huxley membrane (voltage measured from rest, in mV) given a short pulse of current
  const auto rate_with = [](double current) { return [current](const pluss::Series &s) { return membrane::hodgkin_huxley_rate(s, current); }; };
  for (double current : {2.0, 6.0, 10.0}) {
    auto s = membrane::hodgkin_huxley_rest(vec({0.0}));
    s = s.reshape({4});
    const auto pulse = rate_with(current), rest = rate_with(0.0);
    double peak = -1e9, t_peak = 0.0;
    for (int k = 0; k < 200; ++k) {
      s = dynamics::simulate(k < 10 ? pulse : rest, s, 0.0, 0.1, 10);     // current on for the first millisecond
      const double v = flat(s)[0];
      if (v > peak) { peak = v; t_peak = 0.1 * (k + 1); }
    }
    out.writeln("pulse of ", current, " uA/cm^2 for 1 ms: peak voltage ", peak, " mV at ", t_peak, " ms, voltage after 20 ms ", flat(s)[0], " mV");
  }
}
