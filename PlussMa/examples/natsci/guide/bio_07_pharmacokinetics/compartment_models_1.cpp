#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace pk = biology::pharmacokinetics;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // two compartments: blood (0) and tissue (1). Drug moves blood -> tissue at 0.4/h, tissue -> blood at 0.2/h,
  // and is eliminated from blood at 0.3/h.
  const auto transfer = mat({{0.0, 0.4}, {0.2, 0.0}});
  const auto k = pk::rate_matrix(transfer, vec({0.3, 0.0}));
  const auto dose = vec({100.0, 0.0});
  const auto times = vec({0.0, 1.0, 2.0, 4.0, 8.0, 24.0});
  const auto amounts = pk::response(k, dose, times);   // [times, compartments]
  out.writeln("hours   ", flat(times));
  out.writeln("blood   ", flat(amounts.select(-1, 0)));
  out.writeln("tissue  ", flat(amounts.select(-1, 1)));
  out.writeln("total exposure (amount x hours), blood and tissue = ", flat(pk::auc_infinity(k, dose)));

  // the two disposition rates and the terminal half-life
  const auto macro = pk::two_compartment_macro(vec({0.3}), vec({0.4}), vec({0.2}));
  out.writeln("fast rate alpha = ", flat(macro.alpha), ", slow rate beta = ", flat(macro.beta));
  out.writeln("terminal half-life (h) = ", flat(pk::half_life(macro.beta)));

  // repeated doses: the lowest amount just before each dose once the pattern has settled
  out.writeln("trough with a 100 dose every 12 h = ", flat(pk::steady_state_trough(k, dose, 12.0)));
  // a single oral dose absorbed at 1.5/h and eliminated at 0.3/h
  out.writeln("oral dose, central amount at 1, 2, 4, 8 h = ", flat(pk::bateman(vec({1.0, 2.0, 4.0, 8.0}), 100.0, 1.5, 0.3)));
}
