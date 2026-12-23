#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;
namespace pd = chemistry::polymer_dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6).with_sep(""));
  // a chain of 8 beads: the connectivity matrix and its eigenvalues a_p = 4 sin^2(p pi / 16)
  out.writeln("connectivity row 0 ", pd::rouse_matrix(8).select(0, 0));
  out.writeln("connectivity row 3 ", pd::rouse_matrix(8).select(0, 3));
  const auto a = pd::rouse_eigenvalues(8);
  out.writeln("eigenvalues        ", a);
  // the spectrum of the matrix itself agrees with the formula
  const auto numeric = pluss::ma::math::linalg::eigh(pd::rouse_matrix(8)).eigenvalues;
  out.writeln("numeric spectrum   ", numeric);
}
