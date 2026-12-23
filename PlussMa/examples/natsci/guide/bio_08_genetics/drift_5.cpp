#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace genetics = biology::genetics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a simulation that stops before the populations are absorbed leaves frequencies strictly between 0 and 1
  const auto p0 = vec(std::vector<double>(200, 0.5));
  for (int limit : {50, 2000}) {
    const auto run = genetics::simulate(p0, 100, genetics::additive(0.0), limit, 7);
    const auto count = [&](const pluss::Series &mask) { return static_cast<int>(mask.to(pluss::ScalarType::Float64).sum().item<double>()); };
    const int fixed = count(run.frequency.ge(1.0)), lost = count(run.frequency.le(0.0)), open = count(run.frequency.lt(1.0).logical_and(run.frequency.gt(0.0)));
    out.writeln("limit ", limit, " generations: fixed ", fixed, ", lost ", lost, ", still polymorphic ", open, ", absorbed: ", run.absorbed ? "yes" : "no");
  }
}
