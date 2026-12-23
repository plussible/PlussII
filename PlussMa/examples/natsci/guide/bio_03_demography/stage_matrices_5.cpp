#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace structured = biology::population::structured;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // column j holds what a stage-j individual becomes. Writing the matrix the other way round (row j) keeps lambda but swaps the meanings
  const auto a = mat({{0.0, 0.0, 4.0}, {0.4, 0.3, 0.0}, {0.0, 0.5, 0.8}});
  for (const auto &m : {a, a.t()}) {
    const auto e = structured::dominant(m);
    out.writeln("lambda ", flat(e.lambda), ", stable mix ", flat(e.right), ", reproductive value ", flat(e.left));
  }
}
