#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace common = pluss::ma::natsci::common;
namespace spatial = common::spatial;
using Len = common::ScalarQuantity<common::Length>;

int main() {
  OutputEngine out;
  const auto h = Len::from_si(0.1);
  try { spatial::make_periodic_grid({2, 8}, {h, h}); } catch (const pluss::Error &e) { out.writeln("two cells along an axis: ", e.message()); }
  try { spatial::make_periodic_grid({8, 8}, {h, Len::from_si(0.0)}); } catch (const pluss::Error &e) { out.writeln("zero spacing: ", e.message()); }
  try { spatial::make_periodic_grid({8, 8}, {h}); } catch (const pluss::Error &e) { out.writeln("one spacing for two axes: ", e.message()); }
  const auto grid = spatial::make_periodic_grid({8, 8}, {h, h});
  const pluss::Series f = pluss::series::zeros({8, 6}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64));
  try { spatial::laplacian(f, grid); } catch (const pluss::Error &e) { out.writeln("field 8 x 6 on an 8 x 8 grid: ", e.message()); }
  try { spatial::partial(pluss::series::zeros({8, 8}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64)), grid, 2); } catch (const pluss::Error &e) { out.writeln("axis 2 of a 2-D grid: ", e.message()); }
  try { spatial::divergence(pluss::series::zeros({8, 8}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64)), grid); } catch (const pluss::Error &e) { out.writeln("divergence of a scalar field: ", e.message()); }
}
