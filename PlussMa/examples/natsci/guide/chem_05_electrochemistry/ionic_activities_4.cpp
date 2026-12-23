#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace ec = pluss::ma::natsci::common::electrochem;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the charge vector must have one entry per species
  try {
    ec::ionic_strength(vec({0.1, 0.1, 0.1}), vec({1.0, -1.0}));
  } catch (const pluss::Error &e) {
    out.writeln("wrong charge count: ", e.message());
  }
  // the Davies equation at ionic strength 2 mol/kg: the limiting law keeps falling, Davies turns up
  const auto ionic = vec({0.5, 1.0, 2.0, 4.0});
  out.writeln("ionic strength           ", flat(ionic));
  out.writeln("gamma limiting law       ", flat(ec::log10_gamma_limiting(ionic, 1.0).mul(std::log(10.0)).exp()));
  out.writeln("gamma Davies             ", flat(ec::log10_gamma_davies(ionic, 1.0).mul(std::log(10.0)).exp()));
}
