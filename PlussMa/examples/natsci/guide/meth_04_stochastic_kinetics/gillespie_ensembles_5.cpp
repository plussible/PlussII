#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace ssa = pluss::ma::natsci::common::ssa;

int main() {
  OutputEngine out;
  const pluss::Series nu = pluss::series::make({1.0, -1.0}, {2, 1});
  const pluss::Series x0 = pluss::series::full({4, 1}, 5.0, pluss::Config{}.with_dtype(pluss::ScalarType::Float64));
  try {  // a death rate with the wrong sign
    ssa::gillespie([](const pluss::Series &x) { return x.mul(0.0).add(1.0).unite(std::vector<pluss::Series>{x.mul(-0.5)}, -1); }, nu, x0, 5.0);
  } catch (const pluss::Error &e) { out.writeln("negative rate: ", e.message()); }
  try {  // a rate that divides by zero when the population is zero
    ssa::gillespie([](const pluss::Series &x) { return x.mul(0.0).add(1.0).unite(std::vector<pluss::Series>{x.reciprocal()}, -1); }, nu, x0.mul(0.0), 5.0);
  } catch (const pluss::Error &e) { out.writeln("infinite rate: ", e.message()); }
  try {  // a negative initial count
    ssa::gillespie([](const pluss::Series &x) { return x.mul(0.0).add(1.0).unite(std::vector<pluss::Series>{x}, -1); }, nu, x0.neg(), 5.0);
  } catch (const pluss::Error &e) { out.writeln("negative count: ", e.message()); }
}
