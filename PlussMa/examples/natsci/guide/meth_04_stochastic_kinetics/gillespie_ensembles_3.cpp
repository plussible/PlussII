#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace ssa = pluss::ma::natsci::common::ssa;

// pure death: every copy dies independently at rate 1
static pluss::Series death(const pluss::Series &x) { return x; }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  const pluss::Series nu = pluss::series::make({-1.0}, {1, 1});
  const pluss::Series x0 = pluss::series::full({500, 1}, 20.0, pluss::Config{}.with_dtype(pluss::ScalarType::Float64));

  ssa::SsaOptions fixed;
  fixed.seed = 99;
  const auto a = ssa::gillespie(death, nu, x0, 1.0, fixed);
  const auto b = ssa::gillespie(death, nu, x0, 1.0, fixed);
  out.writeln("same seed, same answer: ", a.state.eq(b.state).all().item<bool>() ? "yes" : "no");

  ssa::SsaOptions other = fixed;
  other.seed = 100;
  const auto c = ssa::gillespie(death, nu, x0, 1.0, other);
  out.writeln("different seed, same answer: ", a.state.eq(c.state).all().item<bool>() ? "yes" : "no");
  out.writeln("survivors at t = 1 (seed 99): mean ", a.state.mean().item<double>(), ", exact 20 / e = ", 20.0 / 2.718281828459045);
  out.writeln("survivors at t = 1 (seed 100): mean ", c.state.mean().item<double>());

  // the state at t = 0 is returned untouched
  const auto zero = ssa::gillespie(death, nu, x0, 0.0, fixed);
  out.writeln("events fired when t_end = 0: ", zero.events.sum().item<double>());
}
