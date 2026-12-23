#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace epi = biology::epidemiology;
namespace dynamics = biology::dynamics;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a population of fractions: 99% susceptible, 1% infective. Contacts spread infection at 0.5 per day,
  // and an infective recovers at 0.2 per day.
  const double beta = 0.5, gamma = 0.2;
  const double contact_number = beta / gamma;
  out.writeln("contact number sigma = beta / gamma = ", contact_number);

  // closed-form final size and peak
  const auto sigma = vec({contact_number}), s0 = vec({0.99}), i0 = vec({0.01});
  out.writeln("susceptible left at the end  = ", flat(epi::final_susceptible(sigma, s0, i0)));
  out.writeln("peak infective fraction      = ", flat(epi::peak_infective(sigma, s0, i0)));

  // integrate the model and compare
  const auto rate = [&](const pluss::Series &x) { return epi::sir_rate(x, beta, gamma); };
  const auto start = vec({0.99, 0.01, 0.0});
  for (double t : {10.0, 20.0, 40.0, 200.0})
    out.writeln("day ", t, ": (S, I, R) = ", flat(dynamics::simulate(rate, start, 0.0, t, 4000)));

  // the same epidemic under three contact rates in one batch
  const auto batch = vec({0.99, 0.01, 0.0, 0.99, 0.01, 0.0, 0.99, 0.01, 0.0}).reshape({3, 3});
  const auto betas = vec({0.3, 0.5, 0.8});
  const auto batch_rate = [&](const pluss::Series &x) { return epi::sir_rate(x, betas, gamma); };
  const auto end = dynamics::simulate(batch_rate, batch, 0.0, 300.0, 6000);
  out.writeln("recovered fraction at day 300 for beta = 0.3, 0.5, 0.8: ", flat(end.select(-1, 2)));
}
