#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace population = biology::population;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace demography = population::demography;
namespace structured = population::structured;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // which vital rate matters most? the matrix depends on a juvenile survival s_j and an adult survival s_a; lambda_gradient differentiates lambda with respect to both
  const auto matrix_of = [](const pluss::Series &theta) {
    const auto sj = theta.select(-1, 0).unsqueeze(-1).unsqueeze(-1), sa = theta.select(-1, 1).unsqueeze(-1).unsqueeze(-1);
    const auto jx = mat({{0.0, 0.0}, {1.0, 0.0}}).to(theta.scalar_type()), ax = mat({{0.0, 0.0}, {0.0, 1.0}}).to(theta.scalar_type());
    const auto births = mat({{0.0, 1.5}, {0.0, 0.0}}).to(theta.scalar_type());
    return births.add(jx.mul(sj)).add(ax.mul(sa));
  };
  const auto theta = vec({0.4, 0.8});
  const auto grad = demography::lambda_gradient(matrix_of, theta);
  out.writeln("lambda at (s_j = 0.4, s_a = 0.8) = ", flat(structured::dominant(matrix_of(theta)).lambda));
  out.writeln("d lambda / d s_j, d lambda / d s_a = ", flat(grad));
  // the same gradient for several adult survivals in one batch
  const auto batch = vec({0.4, 0.5, 0.4, 0.8, 0.4, 0.95}).reshape({3, 2});
  out.writeln("batched gradients (s_j, s_a per row) = ", flat(demography::lambda_gradient(matrix_of, batch)));
}
