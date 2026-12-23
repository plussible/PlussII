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
  // entry (i, j) of the transfer matrix is the rate of moving from i to j: transposing it sends the drug the wrong way
  const auto times = vec({1.0, 4.0, 12.0});
  for (const auto &transfer : {mat({{0.0, 0.4}, {0.2, 0.0}}), mat({{0.0, 0.2}, {0.4, 0.0}})}) {
    const auto k = pk::rate_matrix(transfer, vec({0.3, 0.0}));
    const auto amounts = pk::response(k, vec({100.0, 0.0}), times);
    out.writeln("blood ", flat(amounts.select(-1, 0)), ", tissue ", flat(amounts.select(-1, 1)), ", exposure ", flat(pk::auc_infinity(k, vec({100.0, 0.0}))));
  }
}
