#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;
namespace rate = chemistry::rate_theory;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a first-order reaction with a free-energy barrier of 80 kJ/mol, at four temperatures
  const auto temperature = vec({280.0, 300.0, 320.0, 340.0});
  const auto barrier = temperature.mul(0.0).add(80000.0);
  const auto k = rate::eyring_rate(barrier, temperature);
  out.writeln("temperature (K)         ", flat(temperature));
  out.writeln("rate constant (1/s)     ", flat(k));

  // recover the enthalpy and entropy of activation from those rates
  const auto fit = rate::eyring_fit(temperature, k);
  out.writeln("activation enthalpy (kJ/mol) = ", flat(fit.enthalpy.div(1000.0)));
  out.writeln("activation entropy (J/mol/K) = ", flat(fit.entropy));

  // tunnelling raises the rate of a hydrogen transfer: Wigner and Eckart corrections for an imaginary frequency of 1500 cm^-1
  const auto imaginary = temperature.mul(0.0).add(1500.0);
  out.writeln("Wigner correction at those temperatures = ", flat(rate::wigner(imaginary, temperature)));
  const auto forward = temperature.mul(0.0).add(40000.0), backward = temperature.mul(0.0).add(20000.0);
  out.writeln("Eckart correction (barriers 40 and 20 kJ/mol) = ", flat(rate::eckart(forward, backward, imaginary, temperature)));
}
