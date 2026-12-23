#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace common = pluss::ma::natsci::common;
namespace spatial = common::spatial;
using Len = common::ScalarQuantity<common::Length>;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const auto h = Len::from_si(0.5);
  const auto grid = spatial::make_periodic_grid({8, 8}, {h, h});
  // a checkerboard (-1)^(i+j) is the grid's highest-frequency pattern
  std::vector<double> v;
  for (int i = 0; i < 8; ++i) for (int j = 0; j < 8; ++j) v.push_back(((i + j) % 2 == 0) ? 1.0 : -1.0);
  const pluss::Series checker = pluss::make_series(v, {8, 8}).to(pluss::ScalarType::Float64);
  out.writeln("largest |d/dx| of a checkerboard (centred difference): ", spatial::partial(checker, grid, 0).abs().max().item<double>());
  out.writeln("largest |d/dx| with the forward difference:            ", spatial::fwd_diff(checker, grid, 0).abs().max().item<double>());
  out.writeln("largest |laplacian| (compact):                         ", spatial::laplacian(checker, grid).abs().max().item<double>());
  out.writeln("largest |laplacian| (wide):                            ", spatial::wide_laplacian(checker, grid).abs().max().item<double>());
}
