#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

namespace growth = biology::population::growth;
namespace dynamics = biology::dynamics;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // early growth is exponential: with n0 = 0.5 far below the capacity 100, the logistic and exponential curves agree at first
  const auto n0 = vec({0.5, 0.5, 0.5, 0.5});
  const auto t = vec({0.0, 1.0, 3.0, 6.0});
  out.writeln("time                ", t);
  out.writeln("exponential growth  ", growth::exponential(n0, 0.4, t));
  out.writeln("logistic growth     ", growth::logistic(n0, 0.4, 100.0, t));
  // the rate functions are what an integrator needs: the logistic rate at the same sizes
  out.writeln("logistic rate at n0 ", growth::logistic_rate(n0, 0.4, 100.0));
  out.writeln("exponential rate    ", growth::exponential_rate(n0, 0.4));
}
