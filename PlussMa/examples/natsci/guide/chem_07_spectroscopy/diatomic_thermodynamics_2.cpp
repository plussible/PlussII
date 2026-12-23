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
  const auto t = vec({50.0, 100.0, 300.0, 1000.0, 2000.0});
  sp::Diatomic co;
  co.we = 2169.8; co.wexe = 13.29; co.be = 1.9313; co.alphae = 0.0175;
  sp::Diatomic n2;
  n2.we = 2358.6; n2.wexe = 14.3; n2.be = 1.998; n2.alphae = 0.0173; n2.symmetry = 2.0;
  out.writeln("temperature (K)  ", flat(t));
  out.writeln("cp/R of CO       ", flat(sp::cp_over_r(co, t)));
  out.writeln("cp/R of N2       ", flat(sp::cp_over_r(n2, t)));
  // the symmetry number changes the partition function by exactly a factor of two at high T
  out.writeln("q_rot(CO) / q_rot(N2) at 300, 1000 K  ", flat(sp::rotational(co, vec({300.0, 1000.0})).q.div(sp::rotational(n2, vec({300.0, 1000.0})).q)));
}
