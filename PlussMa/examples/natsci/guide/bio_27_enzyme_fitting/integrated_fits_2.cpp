#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace fitting = biology::systems::enzyme_fitting;
namespace enzymes = biology::systems::enzymes;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

static pluss::Series curves(const pluss::Series &t, const pluss::Series &s0, double vmax, double km, double noise) {
  std::vector<pluss::Series> rows;
  for (std::int64_t i = 0; i < s0.numel(); ++i)
    rows.push_back(enzymes::integrated_michaelis_menten(t, s0.select(0, i), vec({vmax}), vec({km})).unsqueeze(0));
  const pluss::Series clean = rows[0].unite(std::vector<pluss::Series>(rows.begin() + 1, rows.end()), 0);
  return clean.add(pluss::series::randn({clean.size(0), clean.size(1)}, pluss::ScalarType::Float64, 7).mul(noise));
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  fitting::ProgressData data;
  data.times = vec({0.5, 1.0, 1.5, 2.0, 3.0, 4.0, 5.0, 6.5, 8.0, 10.0});
  data.initial = vec({0.4, 1.0, 2.5, 6.0});
  data.substrate = curves(data.times, data.initial, 0.9, 1.4, 0.01);

  // five starting guesses, from far too small to far too large, in one call: one row of the guess per fit
  const auto starts = pluss::series::make({{0.2, 0.3}, {1.5, 3.0}, {0.5, 0.7}, {3.0, 0.2}, {0.1, 8.0}}).to(pluss::ScalarType::Float64);
  const auto many = fitting::fit_integrated(data, starts);
  out.writeln("fitted Vmax from five starts ", flat(many.fit.beta.select(1, 0)));
  out.writeln("fitted Km from five starts   ", flat(many.fit.beta.select(1, 1)));
  out.writeln("converged                    ", flat(many.fit.converged));
  out.writeln("iterations                   ", flat(many.fit.iterations));

  // the residuals of one fit, curve by curve: root mean square of what the model leaves unexplained
  const auto resid = many.fit.residuals.select(0, 0).reshape({4, 10});
  out.writeln("rms residual per curve       ", flat(resid.square().mean(1).sqrt()));
  out.writeln("largest residual (any curve) ", resid.abs().max().item<double>());
}
