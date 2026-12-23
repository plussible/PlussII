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
  const auto grid = spatial::make_periodic_grid({4, 4}, {h, h});
  // one 2-D vector field stored as [component, x, y] (here (1, 2) everywhere): the component axis comes BEFORE the grid
  const pluss::Series ux = pluss::series::ones({4, 4}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64));
  const pluss::Series u = ux.unsqueeze(0).unite(std::vector<pluss::Series>{ux.mul(2.0).unsqueeze(0)}, 0);
  out.writeln("divergence of a constant field: shape ", spatial::divergence(u, grid).dim(), "-D, largest value ", spatial::divergence(u, grid).abs().max().item<double>());
  try {  // components stored last, [x, y, component]
    spatial::divergence(u.permute({1, 2, 0}), grid);
  } catch (const pluss::Error &e) { out.writeln("components last: ", e.message()); }
  try {  // three components on a 2-D grid
    spatial::divergence(pluss::series::zeros({3, 4, 4}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64)), grid);
  } catch (const pluss::Error &e) { out.writeln("three components, two axes: ", e.message()); }
}
