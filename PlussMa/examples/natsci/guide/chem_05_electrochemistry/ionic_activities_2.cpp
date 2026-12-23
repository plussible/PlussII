#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace ec = pluss::ma::natsci::common::electrochem;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const auto ionic = vec({0.0001, 0.001, 0.01, 0.1, 0.5});
  out.writeln("ionic strength              ", flat(ionic));
  // gamma for a singly charged ion in the limiting law and in the Davies equation
  out.writeln("gamma+ limiting (z = 1)     ", flat(ec::log10_gamma_limiting(ionic, 1.0).mul(std::log(10.0)).exp()));
  out.writeln("gamma+ Davies   (z = 1)     ", flat(ec::log10_gamma_davies(ionic, 1.0).mul(std::log(10.0)).exp()));
  // a doubly charged ion is pulled in much harder
  out.writeln("gamma Davies    (z = 2)     ", flat(ec::log10_gamma_davies(ionic, 2.0).mul(std::log(10.0)).exp()));
}
