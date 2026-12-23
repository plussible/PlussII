#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace community = biology::population::community;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // out of range arguments are rejected
  try {
    community::random_community(1, 10, 0.5, 1.0, 0.0, 1.0);
  } catch (const pluss::Error &e) {
    out.writeln("one species: ", e.message());
  }
  try {
    community::random_community(10, 10, 0.5, 1.2, 0.0, 1.0);
  } catch (const pluss::Error &e) {
    out.writeln("connectance above one: ", e.message());
  }
  // a small community does not follow the large-community formula closely: the prediction is for many species
  for (std::int64_t species : {5, 20, 80}) {
    const auto m = community::random_community(species, 300, 0.8 / std::sqrt(static_cast<double>(species)), 1.0, 0.0, 1.0, 9);
    out.writeln("S = ", std::vector<double>{static_cast<double>(species)}, "  predicted ", std::vector<double>{community::predicted_abscissa(species, 0.8 / std::sqrt(static_cast<double>(species)), 1.0, 0.0, 1.0)},
                "  mean ", std::vector<double>{community::spectral_abscissa(m).mean().item<double>()},
                "  spread ", std::vector<double>{community::spectral_abscissa(m).std().item<double>()});
  }
}
