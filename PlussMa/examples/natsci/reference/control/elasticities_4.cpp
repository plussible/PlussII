#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ctl = pluss::subsp::natsci::biology::metabolism::control;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const ctl::RateFn mm = [](const pluss::Series &x) { return x.mul(10.0).div(x.add(2.0)); };
  try {
    ctl::elasticities(mm, pluss::make_series({1.0}), 0.0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
