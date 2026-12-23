// A model fit. Two equally weighted Gaussians with a common width are fitted to 120 observations by maximum likelihood (parameters:
// the two means and the log of the width). The likelihood has a built-in second solution, the same fit with the means swapped, and a
// flat ridge where both means coincide. A scan from a grid of means shows both kinds of end point and which one is the fit.
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

namespace optim = pluss::subsp::math::optim;
using Pack = optim::ParameterPack<pluss::Series>;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto f64 = pluss::ScalarType::Float64;
  // 120 observations: a cluster near -2 and a cluster near 2, spread by a fixed wave.
  const pluss::Series index = pluss::series::arange(0.0, 120.0, 1.0, f64);
  const pluss::Series sign = (index - 2.0 * (index / 2.0).floor()) * 4.0 - 2.0;   // alternates -2, 2
  const pluss::Series y = sign + (index * 1.7).sin() * 0.6;

  optim::ConstrainedProblem problem;
  problem.objective.autodiff = [&](const Pack &p) {
    const auto s = p.at("log_width").exp();
    const auto d1 = ((y - p.at("mean_a")) / s).square() * -0.5;
    const auto d2 = ((y - p.at("mean_b")) / s).square() * -0.5;
    // log of the mixture density, written with the larger exponent factored out
    const auto m = d1.maximum(d2);
    const auto log_mix = m + ((d1 - m).exp() + (d2 - m).exp()).log() - std::log(2.0);
    return -(log_mix - s.log()).sum();
  };
  const optim::OptimaOptions options;
  const auto starts = optim::grid_starts({{"mean_a", {-3.0, 0.0, 3.0}}, {"mean_b", {-3.0, 0.0, 3.0}}, {"log_width", {0.0}}});
  const auto found = optim::scan([&](const Pack &x0) { return optim::optima(problem, x0, options); }, starts);

  out.writeln("starts =", found.runs().size(), " converged =", found.converged());
  for (const auto &s : found.solutions()) {
    out.writeln("negative log-likelihood =", s.value, " means =", s.point.at("mean_a").items<double>(), s.point.at("mean_b").items<double>(),
                " width =", s.point.at("log_width").exp().items<double>(), " reached by", s.reached, "runs");
  }
}
