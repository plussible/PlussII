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
  sp::Diatomic n2;
  n2.we = 2358.6; n2.wexe = 14.3; n2.be = 1.998; n2.alphae = 0.0173; n2.symmetry = 2.0;
  // rotational heat capacity of N2 across the temperature at which only a few levels are populated
  const auto t = vec({2.0, 5.0, 10.0, 20.0, 100.0});
  out.writeln("temperature (K)         ", flat(t));
  out.writeln("rotational cv / R       ", flat(sp::rotational(n2, t).var));
  out.writeln("rotational q            ", flat(sp::rotational(n2, t).q));
  // a vibrational constant that is too anharmonic: the ladder stops where the polynomial turns over
  sp::Diatomic soft;
  soft.we = 100.0; soft.wexe = 10.0; soft.be = 1.0; soft.alphae = 0.01;
  out.writeln("soft oscillator, vibrational q at 100, 300, 1000 K  ", flat(sp::vibrational(soft, vec({100.0, 300.0, 1000.0})).q));
}
