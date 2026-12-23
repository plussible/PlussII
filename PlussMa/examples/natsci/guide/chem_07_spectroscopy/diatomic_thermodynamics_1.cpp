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
  // carbon monoxide: constants in cm^-1
  sp::Diatomic co;
  co.we = 2169.8; co.wexe = 13.29; co.be = 1.9313; co.alphae = 0.0175;
  const auto t = vec({100.0, 300.0, 1000.0, 2000.0});
  out.writeln("temperature (K)              ", flat(t));
  const auto rot = sp::rotational(co, t);
  out.writeln("rotational partition function ", flat(rot.q));
  out.writeln("rotational cv / R             ", flat(rot.var));
  const auto vib = sp::vibrational(co, t);
  out.writeln("vibrational partition function ", flat(vib.q));
  out.writeln("vibrational cv / R             ", flat(vib.var));
}
