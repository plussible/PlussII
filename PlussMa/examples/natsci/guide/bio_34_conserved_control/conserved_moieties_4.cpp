#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
namespace control = biology::metabolism::control;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }
// an adenylate-like pair of species: A (charged) and B (discharged), A + B = T always. Reaction 1 charges B -> A at rate k1 B, reactions 2 and 3
// discharge A -> B at rates k2 A and k3 A. Stoichiometry [species, reactions]
static pluss::Series stoich() { return mat({{1.0, -1.0, -1.0}, {-1.0, 1.0, 1.0}}); }
static auto rates(double k1, double k2, double k3) {
  return [=](const pluss::Series &x) {
    const auto a = x.select(-1, 0), b = x.select(-1, 1);
    return b.mul(k1).unsqueeze(-1).unite(std::vector<pluss::Series>{a.mul(k2).unsqueeze(-1), a.mul(k3).unsqueeze(-1)}, -1);
  };
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const auto n = stoich();
  const auto gamma = control::conservation_laws(n);
  const double total = 10.0 / std::sqrt(2.0);  // A + B = 10 in the (non-normalised) units
  // rates with parameters p = (k1, k2, k3) as an argument
  const auto vp = [](const pluss::Series &x, const pluss::Series &p) {
    const auto a = x.select(-1, 0), b = x.select(-1, 1);
    return b.mul(p.select(-1, 0)).unsqueeze(-1).unite(std::vector<pluss::Series>{a.mul(p.select(-1, 1)).unsqueeze(-1), a.mul(p.select(-1, 2)).unsqueeze(-1)}, -1);
  };
  const auto p = vec({3.0, 1.0, 1.0});
  const auto v = rates(3.0, 1.0, 1.0);
  const auto steady = control::steady_state(v, n, vec({5.0, 5.0}), gamma, vec({total}));
  const auto x = steady.state;
  const auto dvdp = control::parameter_derivatives(vp, x, p);
  out.writeln("dv/dp (rows: reactions, columns: k1, k2, k3) ", flat(dvdp));
  const auto c = control::coefficients(n, control::elasticities(v, x), gamma);
  // the response of the steady state to each parameter: R = C dv/dp
  const auto response = control::response(c.concentration, dvdp);
  out.writeln("d(A, B) / d(k1, k2, k3) (rows A and B) ", flat(response));
  // check by changing k1 by a little and solving again
  const auto v2 = rates(3.0 + 1e-5, 1.0, 1.0);
  const auto again = control::steady_state(v2, n, vec({5.0, 5.0}), gamma, vec({total}));
  out.writeln("finite-difference dA/dk1 ", std::vector<double>{(flat(again.state)[0] - flat(x)[0]) / 1e-5});
}
