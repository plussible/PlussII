#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace ssa = pluss::ma::natsci::common::ssa;

int main() {
  OutputEngine out;
  const pluss::Series nu = pluss::series::make({1.0, -1.0}, {2, 1});  // [reactions, species] = [2, 1]
  const pluss::Series x0 = pluss::series::full({4, 1}, 5.0, pluss::Config{}.with_dtype(pluss::ScalarType::Float64));
  const auto both = [](const pluss::Series &x) { return x.mul(0.0).add(1.0).unite(std::vector<pluss::Series>{x}, -1); };
  try {  // propensity returns one number per replicate instead of one per reaction
    ssa::gillespie([](const pluss::Series &x) { return x.select(-1, 0); }, nu, x0, 5.0);
  } catch (const pluss::Error &e) { out.writeln("propensity [B]: ", e.message()); }
  try {  // stoichiometry written species-by-reaction
    ssa::gillespie(both, nu.transpose(0, 1), x0, 5.0);
  } catch (const pluss::Error &e) { out.writeln("stoichiometry [S, R]: ", e.message()); }
  try {  // the initial state is one row, not a [replicates, species] matrix
    ssa::gillespie(both, nu, x0.select(0, 0), 5.0);
  } catch (const pluss::Error &e) { out.writeln("rank-1 state: ", e.message()); }
}
