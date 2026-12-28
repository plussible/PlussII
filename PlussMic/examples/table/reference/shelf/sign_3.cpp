#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto edge = Shelf(pluss::make_series({std::numeric_limits<double>::quiet_NaN(), -0.0, 1e300}));
  out.writeln(edge.sign());
  return 0;
}
