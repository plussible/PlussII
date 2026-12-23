#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace population = biology::population;
namespace structured = population::structured;
namespace demography = population::demography;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // three stages: juvenile, subadult, adult. Column j holds what a stage-j individual becomes in one year.
  const auto a = mat({{0.0, 0.0, 4.0}, {0.4, 0.3, 0.0}, {0.0, 0.5, 0.8}});
  const auto e = structured::dominant(a);
  out.writeln("growth rate lambda    = ", flat(e.lambda));
  out.writeln("stable stage mix      = ", flat(e.right));
  out.writeln("reproductive value    = ", flat(e.left));
  out.writeln("elasticities (rows):  ", flat(structured::elasticity(a, e)));
  out.writeln("damping ratio         = ", flat(demography::damping_ratio(a)));

  // lifetime quantities: split A into fertilities F and transitions T
  const auto fertility = mat({{0.0, 0.0, 1.0}, {0.0, 0.0, 0.0}, {0.0, 0.0, 0.0}});
  out.writeln("net reproductive rate = ", flat(demography::net_reproductive_rate(a, fertility)));
  const auto transitions = a.sub(a.mul(fertility));
  const auto fundamental = demography::fundamental_matrix(transitions);
  out.writeln("expected lifetime (years, from each stage) = ", flat(fundamental.expected_lifetime));

  // how does lambda respond to adult survival? the parameter is the adult-to-adult entry
  const auto matrix_of = [&](const pluss::Series &theta) {
    const auto base = mat({{0.0, 0.0, 4.0}, {0.4, 0.3, 0.0}, {0.0, 0.5, 0.0}}).to(theta.scalar_type());
    const auto adult = mat({{0.0, 0.0, 0.0}, {0.0, 0.0, 0.0}, {0.0, 0.0, 1.0}}).to(theta.scalar_type());
    return base.add(adult.mul(theta.select(-1, 0).unsqueeze(-1).unsqueeze(-1)));
  };
  out.writeln("d lambda / d adult survival = ", flat(demography::lambda_gradient(matrix_of, vec({0.8}))));
}
