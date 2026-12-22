#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const auto sizes = pluss::series::arange(0.0, 31.0, 1.0, pluss::ScalarType::Float64);   // population sizes 0..30
  const auto birth = sizes.mul(sizes.div(30.0).neg().add(1.0)).mul(1.5);                   // 1.5 n (1 - n / 30); zero at 30
  const auto death = sizes;                                                                // per-capita death rate 1
  const auto q = bd::generator(birth, death);
  const auto qsd = bd::quasi_stationary(q);
  const auto qt = q.slice(0, 1, 31, 1).slice(1, 1, 31, 1);
  const auto residual = qt.transpose(0, 1).matmul(qsd.distribution.unsqueeze(-1)).squeeze(-1).add(qsd.distribution.mul(qsd.decay_rate));
  out.writeln("max |Q_T^T x + mu x| =", residual.abs().amax().item<double>());
}
